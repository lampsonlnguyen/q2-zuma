/* Native Zuma prototype: original level art and track read directly from IPG. */
#include "ps.h"
#include "ro.h"
#include "chain.h"
#include "frog.h"
#include "track.h"
#include "scoring.h"
#include "music.h"
#include "wheel.h"
#include "splash.h"
#include "resume.h"
#include "reconstruction.h"
#include "dialog.h"
#include "say.h"
#include "render_fast.h"
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static void dlabel(const char *s,int cx,int y,int max_width,int scale,uint32_t color);
#define MAX_PATH 4096
#define MAX_BALL 96
typedef ChainPoint P;
static P path[2][MAX_PATH],frog,bonus_sites[4];
static ChainBounds path_bounds[2][CHAIN_BOUND_COUNT(MAX_PATH)];
static unsigned bonus_site_count;
static int pn[2],tracks,active_track;
static unsigned char hidden[2][MAX_PATH];
static uint32_t bg[VIEW_W*VIEW_H];
/* Original 320x240 canvas, uniformly scaled to fit the Q2 display.
 * The 306x221 map inset is inferred from the decorative frame. */
enum { ORIGINAL_X=11, ORIGINAL_Y=28, ORIGINAL_W=352, ORIGINAL_H=264 };
static int original_x(int x){return ORIGINAL_X+x*ORIGINAL_W/320;}
static int original_y(int y){return ORIGINAL_Y+y*ORIGINAL_H/240;}
/* IPG geometry is in full 320x240 canvas coordinates, not plane-local.
 * Only the background plane receives the decorative frame inset. */
static P map_point(float x,float y){return (P){ORIGINAL_X+x*(ORIGINAL_W/320.0f),ORIGINAL_Y+y*(ORIGINAL_H/240.0f)};}

static unsigned seed=1234567;
static int menu_wheel_threshold=28*16;
static int aim_wheel_percent=50;
static unsigned stage_colors=5;
static unsigned random_draw(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static unsigned random_color(void){return random_draw()%stage_colors;}
static int le16s(const uint8_t *p){unsigned v=p[0]|((unsigned)p[1]<<8);return v>=32768?(int)v-65536:(int)v;}
/* Original PCM effects converted once to the unsigned mono format of the
 * Challenger Deep mixer. Keep sample storage alive until all channels stop. */
enum { FIRE, SWAP, CLICK, MATCH, CLEAR, BUTTON, WARNING, SFX_SLOW, SFX_REVERSE, SFX_ACCURACY, SFX_BOMB, SFX_CHAIN, SFX_LAND, SFX_ROLL, SFX_GAP, SFX_JEWEL, SFX_COIN, SFX_VANISH, SFX_EXTRA_LIFE, SFX_CHIME1, SFX_CHIME2, SFX_CHIME3, SFX_CHIME4, SFX_CHIME5, EFFECT_COUNT };
static Sound effects[EFFECT_COUNT];
static unsigned sfx_volume=80,ambience_volume=35,music_volume=50,master_volume=100;
/* Q2 audio=1 stops system music. Auto therefore uses the game's tracks. */
enum { MUSIC_AUTO,MUSIC_OFF,MUSIC_ON };
static unsigned music_source=MUSIC_AUTO;
static Sound music;
static int music_channel=-1;
static int ambience_channel=-1;
static unsigned challenge_best[80];
static void settings_load(void){
 unsigned v[6]={0};int checked=0;
 unsigned n=record_read("zuma.settings",v,sizeof v,&checked);
 if((n==sizeof v||( !checked&&(n==3*sizeof(unsigned)||n==4*sizeof(unsigned))))&&
    v[0]==0x5a534531u&&v[1]<=100&&v[2]<=100){
  sfx_volume=v[1];ambience_volume=v[2];
  if(n>=4*sizeof(unsigned)&&v[3]<=100){music_volume=v[3]?v[3]:50;music_source=v[3]?MUSIC_AUTO:MUSIC_OFF;}
  if(n==sizeof v&&v[4]<=100&&v[5]<=MUSIC_ON){master_volume=v[4];music_source=v[5];}
 }else if(access("zuma.settings",F_OK)==0)logf_("Settings invalid; defaults retained");
 unsigned scores[81];
 n=record_read("zuma.challenge",scores,sizeof scores,&checked);
 if(n==sizeof scores&&scores[0]==0x5a434831u)
  memcpy(challenge_best,scores+1,sizeof challenge_best);
 else if(access("zuma.challenge",F_OK)==0)logf_("Challenge scores invalid; defaults retained");
}
static void settings_save(void){
 unsigned v[]={0x5a534531u,sfx_volume,ambience_volume,music_volume,master_volume,music_source};
 if(!record_write("zuma.settings","zuma.settings.tmp",v,sizeof v))logf_("Settings write failed");
}
static void challenge_record(unsigned index,unsigned score){
 if(index>=80||score<=challenge_best[index])return;
 challenge_best[index]=score;
 unsigned v[81];v[0]=0x5a434831u;memcpy(v+1,challenge_best,sizeof challenge_best);
 if(!record_write("zuma.challenge","zuma.challenge.tmp",v,sizeof v))logf_("Challenge score write failed");
}

static unsigned le16(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static unsigned le32(const uint8_t *p){return le16(p)|(le16(p+2)<<16);}
static int pcm16(const uint8_t *p){unsigned v=le16(p);return v>=32768?(int)v-65536:(int)v;}
static void load_effects(Zip *z){
 static const char *names[]={
 "audio/zuma_fireball1.wav","audio/zuma_ballswap.wav","audio/zuma_ballclick1.wav",
 "audio/zuma_ballsdestroyed1.wav","audio/zuma_endoflevelpop1.wav",
 "audio/zuma_button1.wav","audio/zuma_warning1.wav",
 "audio/zuma_slowdown1.wav","audio/zuma_reverse1.wav","audio/zuma_accuracy3.wav",
 "audio/zuma_bombexplode.wav","audio/zuma_chain1.wav","audio/zuma_frogland2.wav","audio/zuma_rolling.wav","audio/zuma_gapbonus1.wav","audio/zuma_jewelappear.wav","audio/zuma_coingrab.wav","audio/zuma_gemvanishes.wav","audio/zuma_extralife.wav",
 "audio/zuma_chime1.wav","audio/zuma_chime2.wav","audio/zuma_chime3.wav","audio/zuma_chime4.wav","audio/zuma_chime5.wav"};
 unsigned loaded_effects=0;
 for(int i=0;i<EFFECT_COUNT;i++){
  unsigned n=0;uint8_t *p=zip_read(z,names[i],&n);
  if(!p){logf_("Sound effect missing: %s",names[i]);continue;}
  unsigned rate=0,ch=0,bytes=0;const uint8_t *samples=0;
  if(n>=12&&!memcmp(p,"RIFF",4)&&!memcmp(p+8,"WAVE",4)){
   for(unsigned off=12;off<=n&&n-off>=8;){
    unsigned len=le32(p+off+4);
    if(len>n-off-8)break;
    const uint8_t *q=p+off+8;
    if(!memcmp(p+off,"fmt ",4)&&len>=16&&le16(q)==1&&le16(q+14)==16){
     ch=le16(q+2);rate=le32(q+4);
    }else if(!memcmp(p+off,"data",4)){samples=q;bytes=len;}
    off+=8+len;
    if(len&1){if(off==n)break;off++;}
   }
  }
  if(samples&&(ch==1||ch==2)&&rate>=8000&&rate<=48000){
   unsigned frames=bytes/(2*ch);
   /* Mixer uses 16.16 positions; cap to 65535 samples. */
   if(frames>0&&frames<=65535){
    uint8_t *mono=malloc(frames);
    if(mono){
     for(unsigned j=0;j<frames;j++){
      int v=pcm16(samples+j*2*ch);
      if(ch==2)v=(v+pcm16(samples+j*4+2))/2;
      mono[j]=(uint8_t)((v+32768)/256);
     }
     effects[i]=(Sound){mono,frames,rate};loaded_effects++;
    }
   }
  }
  if(!effects[i].data)logf_("Sound effect unavailable: %s",names[i]);
  free(p);
 }
 logf_("Original sound effects: %u/%u loaded",loaded_effects,(unsigned)EFFECT_COUNT);
}
static int audio_gain(unsigned v){return (int)(256u*v*master_volume/10000u);}
static void effect(int i){if(effects[i].data&&sfx_volume)snd_play(&effects[i],audio_gain(sfx_volume),0,0);}
static void ambience_stop(void){if(ambience_channel>=0)snd_stop(ambience_channel);ambience_channel=-1;}
static void ambience_start(void){ambience_stop();if(ambience_volume&&effects[SFX_ROLL].data)ambience_channel=snd_play(&effects[SFX_ROLL],audio_gain(ambience_volume),0,1);}

/* One worker owns a separate ZIP handle; only the main thread owns playback.
 * Keep one decoded track for retries, never allocate a second cached track. */
static pthread_t music_thread;
static pthread_mutex_t music_lock=PTHREAD_MUTEX_INITIALIZER;
static int music_pending,music_ready,music_cached=-1,music_requested=-1,music_desired=0,music_paused=0;
static int music_active,music_scene=-1,music_failed=-1;
static Sound music_result;
static const char *const music_names[]={"m1","m2","m4","m5","m6"};
static void *music_worker(void *unused){
 (void)unused;
 Zip *archive=zip_open("Zuma 1.0.ipg");
 Sound result=archive?music_load(archive,music_names[music_requested]):(Sound){0};
 if(archive)zip_close(archive);
 pthread_mutex_lock(&music_lock);
 music_result=result;music_ready=1;
 pthread_mutex_unlock(&music_lock);
 return 0;
}
static void music_silence(void){
 if(music_channel>=0)snd_stop(music_channel);
 music_channel=-1;
}
static void music_stop(void){
 music_active=0;
 music_silence();
}
static void music_join(void){
 if(!music_pending)return;
 pthread_join(music_thread,0);
 music_pending=0;
 music_ready=0;
 music=music_result;music_result=(Sound){0};
 music_cached=music.data?music_requested:-1;
}
/* Main-thread-only playback state. Never join an unfinished decoder merely
 * because a menu button selected another track. Only one decode can run. */
static int music_enabled(void){return music_source!=MUSIC_OFF&&snd_on();}
static void music_begin(void){
 if(!music_active||!music_enabled()||music_pending||music_paused||
    !audio_gain(music_volume)||music_failed==music_desired)return;
 if(music_cached==music_desired&&music.data){
  if(music_channel<0&&!music_paused&&audio_gain(music_volume)>0)
   music_channel=snd_play(&music,audio_gain(music_volume),0,1);
  return;
 }
 free((void *)music.data);music=(Sound){0};music_cached=-1;
 music_requested=music_desired;
 music_pending=!pthread_create(&music_thread,0,music_worker,0);
 if(!music_pending){music_failed=music_desired;logf_("Music: worker creation failed");}
}
static void music_poll(void){
 if(!music_pending)return;
 pthread_mutex_lock(&music_lock);
 int ready=music_ready;
 pthread_mutex_unlock(&music_lock);
 if(!ready)return;
 music_join();
 if(!music.data)music_failed=music_requested;
 else if(music_failed==music_requested)music_failed=-1;
 /* Stopped, paused, muted or disabled scenes cannot restart from a late decode. */
 music_begin();
}
static void music_start(unsigned scene){
 if(music_scene!=(int)scene){
  music_silence();music_scene=(int)scene;
  music_desired=(int)(scene%5);music_failed=-1;
 }
 music_active=1;
 music_begin();
}
static void music_select(unsigned track){
 music_silence();music_desired=(int)(track%5);music_failed=-1;
 music_begin();
}
static void music_apply(void){
 if(!music_active||!music_enabled()){music_silence();return;}
 if(music_channel>=0){
  snd_set(music_channel,audio_gain(music_volume),0);
  snd_pause(music_channel,music_paused);
 }else if(!music_paused)music_begin();
}
/* Original iPod manual: in main/pause menus Play toggles music, Previous
 * and Next change tracks. Q2 wheel remains the menu navigation control. */
static int music_menu_key(int key){
 if(key==K_PLAY){
  music_paused=!music_paused;music_apply();return 1;
 }
 if(key==K_PREV||key==K_NEXT){
  if(music_enabled())music_select((unsigned)((music_desired+(key==K_PREV?4:1))%5));
  return 1;
 }
 return 0;
}
static void music_release(void){
 music_stop();music_join();
 free((void *)music.data);music=(Sound){0};music_cached=-1;music_failed=-1;music_scene=-1;
}
static void release_effects(void){
 music_release();ambience_stop();snd_stop_all();
 for(int i=0;i<EFFECT_COUNT;i++){free((void *)effects[i].data);effects[i]=(Sound){0};}
}
/* aGML maps global background ID (path index + 5) to each archive's local plane. */
typedef struct {const char *archive;unsigned background,track,metadata;} LevelDef;
static const LevelDef maps[]={
 {"zuma_levels_0a.ro",5,3500,3551},
 {"zuma_levels_0a.ro",2,3501,3552},
 {"zuma_levels_2a.ro",2,3502,3553},
 {"zuma_levels_1a.ro",6,3503,3554},
 {"zuma_levels_2a.ro",7,3504,3555},
 {"zuma_levels_0a.ro",7,3505,3556},
 {"zuma_levels_1a.ro",4,3506,3557},
 {"zuma_levels_2a.ro",6,3507,3558},
 {"zuma_levels_0a.ro",3,3508,3559},
 {"zuma_levels_2a.ro",5,3509,3560},
 {"zuma_levels_1a.ro",5,3510,3561},
 {"zuma_levels_1a.ro",7,3511,3562},
 {"zuma_levels_0a.ro",1,3512,3563},
 {"zuma_levels_2a.ro",3,3513,3564},
 {"zuma_levels_0a.ro",4,3514,3565},
 {"zuma_levels_1a.ro",1,3515,3566},
 {"zuma_levels_2a.ro",1,3516,3567},
 {"zuma_levels_2a.ro",4,3517,3568},
 {"zuma_levels_0a.ro",6,3518,3569},
 {"zuma_levels_1a.ro",2,3519,3570},
 {"zuma_levels_1a.ro",3,3520,3571},
 {"zuma_levels_final.ro",1,3521,3572}
};
typedef struct {unsigned id,map,colors,initial,speed,goal;} Stage;
static Stage stages[80];
static unsigned level_count;
#define LEVEL_COUNT level_count
static int load_catalog(Zip *z){
 unsigned n=0;uint8_t *p=zip_read(z,"zuma_game.ro",&n);Resource config;
 int ok=p&&ro_get(p,n,"aSET",3550,&config)&&config.size>=34+34;
 if(ok){
  for(unsigned off=34;off+34<=config.size&&level_count<80;off+=34){
   const uint8_t *q=config.data+off;
   unsigned id=le16(q),map=le16(q+2),initial=le16(q+4),speed=le16(q+8),colors=le16(q+12),goal=le16(q+6);
   if(!id||map>=sizeof maps/sizeof maps[0]||colors<4||colors>6||initial<1||initial>30||speed<1||speed>100||goal<100||goal>10000){ok=0;break;}
   stages[level_count++]=(Stage){id,map,colors,initial,speed,goal};
  }
 }
 free(p);logf_("Adventure catalog: %u stages",level_count);
 return ok&&level_count==76;
}
static int cached_map=-1;
static int load(Zip *z,int level){
 if(level<0||(unsigned)level>=LEVEL_COUNT)return 0;
 unsigned map=stages[level].map;
 if(cached_map==(int)map){active_track=0;logf_("Stage %u: reused map %u",stages[level].id,map);return 1;}
 cached_map=-1;
 const LevelDef *def=&maps[map];
 unsigned n,m,w,h;uint32_t pal[256];const uint8_t *pix;Resource art,track,center,layout;
 TrackLayout tl;
 uint8_t *a=zip_read(z,def->archive,&n),*g=zip_read(z,"zuma_game.ro",&m);
 int ok=0;
 if(!a||!g)logf_("Level %d: missing archive member",level+1);
 else if(!ro_get(a,n,"aPLN",def->background,&art))logf_("Level %d: background resource missing",level+1);
 else if(!ro_plane(art,&w,&h,pal,&pix))logf_("Level %d: invalid background (%u bytes)",level+1,art.size);
 else if(!((w==306&&h==221)||(w==320&&h==240)))logf_("Level %d: unexpected dimensions %u x %u",level+1,w,h);
 else if(!ro_get(g,m,"aLLL",def->track,&track))logf_("Level %d: path %u missing",level+1,def->track);
 else if(!ro_get(g,m,"aLLL",def->metadata,&center))logf_("Level %d: metadata %u missing",level+1,def->metadata);
 else if(!ro_get(g,m,"aLLL",def->track+22,&layout)||!track_layout(layout.data,layout.size,track.size/4,&tl))logf_("Level %d: invalid track layout",level+1);
 else if(center.size<4||track.size<8||track.size%4)logf_("Level %d: invalid metadata/path sizes %u/%u",level+1,center.size,track.size);
 else {ok=1;logf_("Level %d: background %u x %u, path %u bytes, metadata %u bytes",level+1,w,h,track.size,center.size);}
 if(ok){
  memset(bg,0,sizeof bg);
  int left=(320-(int)w)/2,top=h==221?12:0;
  int x0=original_x(left),y0=original_y(top);
  int dw=original_x(left+(int)w)-x0,dh=original_y(top+(int)h)-y0;
  for(int y=0;y<dh;y++)for(int x=0;x<dw;x++)bg[(y+y0)*VIEW_W+x+x0]=pal[pix[(y*h/dh)*w+x*w/dw]];
  frog=map_point(le16s(center.data),le16s(center.data+2));
  /* Original map metadata contains four candidate bonus coordinates.
   * Their timing and exact meaning are not established by the resource alone. */
  bonus_site_count=0;
  if(center.size>=164)for(unsigned i=0;i<4;i++){
   int x=le16s(center.data+132+4*i),y=le16s(center.data+134+4*i);
   if(x>=0&&y>=0&&(unsigned)x<w&&(unsigned)y<h)
    bonus_sites[bonus_site_count++]=map_point(x,y);
  }
  logf_("Map candidate bonus sites: %u",bonus_site_count);
  tracks=tl.split<track.size/4?2:1;active_track=0;pn[0]=pn[1]=0;
  memset(hidden,0,sizeof hidden);
  for(unsigned i=0;i+7<track.size;i+=4){
   unsigned raw=i/4;
   if(raw+1==tl.split)continue;
   int ax=le16s(track.data+i),ay=le16s(track.data+i+2);
   int bx=le16s(track.data+i+4),by=le16s(track.data+i+6);
   /* Map 6 wraps the signed X coordinate outside the display. */
   if(stages[level].map==6){if(ax<0&&ax<-30000)ax+=65536;if(bx<0&&bx<-30000)bx+=65536;}
   P p=map_point(ax*3.0f/256,ay*3.0f/256);
   P q=map_point(bx*3.0f/256,by*3.0f/256);
   float dx=q.x-p.x,dy=q.y-p.y;
   int steps=(int)(fsqrt(dx*dx+dy*dy)+0.5f);
   if(steps>12){ok=0;break;}
   int t=raw>=tl.split?1:0;
   if(steps>MAX_PATH-pn[t]){ok=0;break;}
   for(int j=0;j<steps;j++){
    hidden[t][pn[t]]=(unsigned char)track_hidden(&tl,raw);
    path[t][pn[t]++]=(P){p.x+dx*j/steps,p.y+dy*j/steps};
   }
  }
  for(int t=0;t<tracks;t++){
   if(pn[t]<300)ok=0;
   if(ok)chain_build_bounds(path[t],pn[t],path_bounds[t]);
  }
  logf_("Stage %u map %u: %d tracks, %d/%d samples, valid %d",stages[level].id,stages[level].map,tracks,pn[0],pn[1],ok);
 }
 free(a);free(g);if(ok)cached_map=(int)map;return ok;
}
static int covered(float d){return d>=0&&hidden[active_track][clampi((int)d,0,pn[active_track]-1)];}
static P pos(float d){return chain_track_point(path[active_track],pn[active_track],d);}
/* Decode one source frame at a time; retain only the scaled gameplay art. */
static uint32_t scaled_marbles[6][10][20*20];
static int marble_ready;
static uint32_t frog_art[FROG_POSES][52*52],skull_art[8][44*44],skull_ring[44*44];
static uint32_t aim_dot[6][7*7];
static int aim_ready;
static int skull_ring_ready;
static unsigned frog_frames,skull_frames;
static int frog_ready,skull_ready;
static void load_marbles(Zip *z){
 unsigned n=0,w,h;uint8_t *p=zip_read(z,"zuma_game.ro",&n);Resource bank;
 static const unsigned base[]={100,125,200,150,175,225};
 marble_ready=p&&ro_get(p,n,"aBST",9,&bank);
 uint32_t source[17*17];
 for(unsigned c=0;c<6&&marble_ready;c++)for(unsigned f=0;f<10;f++){
  if(!ro_sprite(bank,base[c]+f,source,17*17,&w,&h)||w!=17||h!=17){marble_ready=0;break;}
  render_scale(scaled_marbles[c][f],20,20,source,17,17);
 }
 /* Original 7x7 bright dots, color order matched to the marble atlas. */
 static const unsigned dot_id[]={363,364,367,365,366,368};
 aim_ready=p&&ro_get(p,n,"aBST",9,&bank);
 for(unsigned i=0;i<6&&aim_ready;i++)
  aim_ready=ro_sprite(bank,dot_id[i],aim_dot[i],49,&w,&h)&&w==7&&h==7;
 frog_ready=p&&ro_get(p,n,"aBST",11,&bank)&&ro_sprite(bank,347,frog_art[0],52*52,&w,&h)&&w==52&&h==52;
 frog_frames=frog_ready?1:0;
 /* 348/349 are eye overlays, 350 the lip, 351 the tongue.
  * 352 is a small corner fragment, not a complete firing pose. */
 if(frog_ready)for(unsigned i=1;i<FROG_POSES;i++){
  if(!ro_sprite(bank,347+i,frog_art[i],52*52,&w,&h)||w!=52||h!=52)break;
  /* Keep the eye overlay in its face region; 348 also has a stray
   * colored pixel below the eyes in the original resource. */
  if(i==FROG_HALF)for(unsigned j=31*52;j<52*52;j++)frog_art[i][j]=0;
  frog_compose(frog_art[i],frog_art[0],frog_art[i],52*52);
  frog_frames++;
 }
 logf_("Original aiming dots: %s",aim_ready?"loaded":"unavailable");
 skull_ready=p&&ro_get(p,n,"aBST",5,&bank)&&ro_sprite(bank,419,skull_art[0],44*44,&w,&h)&&w==44&&h==44;
 skull_ring_ready=skull_ready&&ro_sprite(bank,418,skull_ring,44*44,&w,&h)&&w==44&&h==44;
 skull_frames=skull_ready?1:0;
 if(skull_ready)for(unsigned i=1;i<7;i++){
  if(!ro_sprite(bank,419+i,skull_art[i],44*44,&w,&h)||w!=44||h!=44)break;
  skull_frames++;
 }
 logf_("Animation frames: frog %u, skull %u",frog_frames,skull_frames);
 free(p);
 logf_("Original frog: %s; skull: %s",frog_ready?"loaded":"unavailable",skull_ready?"loaded":"unavailable");
 logf_("Original marble frames: %s",marble_ready?"loaded":"unavailable");
}
/* Bounded rendering caches: 60 scaled marbles, 7 skull poses and
 * eight recently used frog orientations. All source art remains in the IPG. */
#define ROT_SIDE 95
#define ROT_SLOTS 8
#define ROT_STEPS 200
typedef struct {const uint32_t *source;int angle;unsigned age;uint32_t px[ROT_SIDE*ROT_SIDE];} RotCache;
static RotCache rotations[ROT_SLOTS];
static unsigned rotation_age,rotation_hits,rotation_misses;
static uint32_t shadow_px[19*19];
static unsigned roll_frame;
static uint32_t original_shadow[17*17];
static int shadow_ready;
static inline void pixel(int x,int y,uint32_t v,unsigned alpha){
 if(!alpha||x<clip_x0||x>=clip_x1||y<clip_y0||y>=clip_y1)return;
 uint32_t *d=fb+y*VIEW_W+x;
 if(alpha>=256){*d=v;return;}
 uint32_t rb=((v&0xff00ffu)*alpha+(*d&0xff00ffu)*(256-alpha))>>8&0xff00ffu;
 uint32_t g=((v&0xff00u)*alpha+(*d&0xff00u)*(256-alpha))>>8&0xff00u;
 *d=rb|g;
}
static void rgba_blit(const uint32_t *src,int w,int h,int x,int y){
 int x0=clampi(clip_x0-x,0,w),x1=clampi(clip_x1-x,0,w);
 int y0=clampi(clip_y0-y,0,h),y1=clampi(clip_y1-y,0,h);
 if(x0>=x1||y0>=y1)return;
 for(int yy=y0;yy<y1;yy++){
  const uint32_t *s=src+yy*w;
  uint32_t *d=fb+(y+yy)*VIEW_W+x+x0;
  for(int xx=x0;xx<x1;xx++,d++){
   uint32_t v=s[xx];unsigned alpha=v>>24;
   if(!alpha)continue;
   if(alpha==255){*d=v;continue;}
   uint32_t rb=((v&0xff00ffu)*alpha+(*d&0xff00ffu)*(256-alpha))>>8&0xff00ffu;
   uint32_t g=((v&0xff00u)*alpha+(*d&0xff00u)*(256-alpha))>>8&0xff00u;
   *d=rb|g;
  }
 }
}
static void render_cache_init(void){
 for(int y=-9;y<=9;y++)for(int x=-9;x<=9;x++){
  int d=x*x+y*y;
  shadow_px[(y+9)*19+x+9]=(uint32_t)(d<=49?74:d<=81?45:0)<<24;
 }
}
static void marble_shadow(int x,int y){if(shadow_ready)rgba_blit(original_shadow,17,17,x-7,y-5);else rgba_blit(shadow_px,19,19,x-7,y-5);}
static void marble(int x,int y,int c){
 if(marble_ready&&c>=0&&c<6)rgba_blit(scaled_marbles[c][roll_frame%10],20,20,x-10,y-10);
}
static void rotated_art(const uint32_t *src,int size,int cx,int cy,float angle){
 int key=(int)(wrap_pi(angle)*ROT_STEPS/TAU+ROT_STEPS+0.5f)%ROT_STEPS;
 RotCache *slot=&rotations[0];
 for(int i=0;i<ROT_SLOTS;i++){
  RotCache *r=&rotations[i];
  if(r->source==src&&r->angle==key){rotation_hits++;slot=r;goto draw;}
  if(!r->source||(slot->source&&r->age<slot->age))slot=r;
 }
 {
  rotation_misses++;
  float theta=key*TAU/ROT_STEPS,cs=fcos(theta)/1.2f,sn=fsin(theta)/1.2f;
  int radius=size*9/10,side=radius*2+1;
  memset(slot->px,0,(unsigned)(side*side)*sizeof(uint32_t));
  for(int y=-radius;y<=radius;y++){
   float sx=cs*(-radius)+sn*y+size*0.5f;
   float sy=-sn*(-radius)+cs*y+size*0.5f;
   for(int x=-radius;x<=radius;x++,sx+=cs,sy-=sn){
    int ix=(int)sx,iy=(int)sy;
    if(sx>=0&&sy>=0&&ix>=0&&iy>=0&&ix<size&&iy<size)slot->px[(y+radius)*side+x+radius]=src[iy*size+ix];
   }
  }
  slot->source=src;slot->angle=key;
 }
 draw:
 slot->age=++rotation_age;
 {int radius=size*9/10;rgba_blit(slot->px,2*radius+1,2*radius+1,cx-radius,cy-radius);}
}
/* Power-up rules are native approximations; art is read from the IPG. */
enum { NORMAL, SLOW, REVERSE, ACCURACY, BOMB };
/* Provisional timing: isolate tunable gameplay values from rendering. */
#define SLOW_SECONDS 5.0f
#define REVERSE_SECONDS 3.0f
#define ACCURACY_SECONDS 5.0f
#define POWER_LIFETIME 12.0f
#define POWER_INTERVAL 9u
static uint32_t power_art[6][4][17*17], burst_art[13][38*38];
static uint32_t scaled_power[6][4][20*20];
static int power_ready,burst_ready;
static uint32_t sparkle_art[6][10*10];
static int sparkle_ready;
static uint32_t coin_art[COIN_FRAMES][COIN_SIDE*COIN_SIDE];
static uint32_t *temple_backdrop;
static uint32_t temple_idol[137*116],temple_left[108*77],temple_right[113*81];
static uint32_t temple_doors[3][2][3][33*42];
/* First facade and the original green shrine use different door shapes. */
static const unsigned door_w[2][3]={{27,26,26},{28,31,31}},door_h[2][3]={{29,42,28},{23,23,22}};
static uint32_t blast_art[BLAST_FRAMES][BLAST_SIDE*BLAST_SIDE];
static int blast_ready;
static int temple_ready;
static void load_special(Zip *z){
 unsigned n=0,w,h;uint8_t *p=zip_read(z,"zuma_game.ro",&n);Resource bank;
 static const unsigned base[]={100,125,200,150,175,225};
 power_ready=p&&ro_get(p,n,"aBST",9,&bank);
 for(int c=0;c<6&&power_ready;c++)for(int i=0;i<4;i++)
  if(!ro_sprite(bank,base[c]+10+(i==0?3:i==1?1:i==2?0:2),power_art[c][i],17*17,&w,&h)||w!=17||h!=17){power_ready=0;break;}
 if(power_ready)for(int c=0;c<6;c++)for(int i=0;i<4;i++)render_scale(scaled_power[c][i],20,20,power_art[c][i],17,17);
 burst_ready=p&&ro_get(p,n,"aBST",10,&bank);
 for(int i=0;i<13&&burst_ready;i++)
  if(!ro_sprite(bank,332+i,burst_art[i],38*38,&w,&h)||w!=38||h!=38)burst_ready=0;
 sparkle_ready=p&&ro_get(p,n,"aBST",6,&bank);
 shadow_ready=sparkle_ready&&ro_sprite(bank,486,original_shadow,17*17,&w,&h)&&w==17&&h==17;
 for(unsigned i=0;i<6&&sparkle_ready;i++)sparkle_ready=ro_sprite(bank,466+i,sparkle_art[i],100,&w,&h)&&w==10&&h==10;
 temple_ready=p&&ro_get(p,n,"aBST",4,&bank)
  &&ro_sprite(bank,414,temple_idol,137*116,&w,&h)&&w==137&&h==116
  &&ro_sprite(bank,415,temple_left,108*77,&w,&h)&&w==108&&h==77
  &&ro_sprite(bank,416,temple_right,113*81,&w,&h)&&w==113&&h==81;
 for(unsigned state=0;state<3&&temple_ready;state++){
  temple_ready=ro_get(p,n,"aBST",state+1,&bank);
  for(unsigned group=0;group<2&&temple_ready;group++)
   for(unsigned i=0;i<3&&temple_ready;i++)
    temple_ready=ro_sprite(bank,369+12*state+9*group+i,temple_doors[state][group][i],33*42,&w,&h)&&w==door_w[group][i]&&h==door_h[group][i];
 }
 blast_ready=p&&ro_get(p,n,"aBST",8,&bank);
 for(unsigned i=0;i<BLAST_FRAMES&&blast_ready;i++){
  blast_ready=ro_sprite(bank,510+i,blast_art[i],BLAST_SIDE*BLAST_SIDE,&w,&h)&&w==BLAST_SIDE&&h==BLAST_SIDE;
  if(blast_ready)for(unsigned j=0;j<BLAST_SIDE*BLAST_SIDE;j++)
   blast_art[i][j]=recon_glow(0,blast_art[i][j]);
 }
 logf_("Original explosion animation: %s",blast_ready?"loaded":"unavailable");
 recon_coins(coin_art);
 /* Allocate the landscape only while entering a temple, not during gameplay. */
 free(p);logf_("Power-up art: %d; burst art: %d; sparkles: %d; shadow: %d; temple pieces: %d",power_ready,burst_ready,sparkle_ready,shadow_ready,temple_ready);
}
typedef struct {P p;float age;int sparkle;} Burst;
static Burst bursts[32];
static unsigned burst_cursor;
static Burst blasts[BLAST_SLOTS];
static unsigned blast_cursor;
static void spawn_burst(P p){bursts[burst_cursor++%32]=(Burst){p,0.001f,0};}
static void spawn_sparkle(P p){if(sparkle_ready)bursts[burst_cursor++%32]=(Burst){p,0.001f,1};}
static void spawn_blast(P p){
 if(blast_ready)blasts[blast_cursor++%BLAST_SLOTS]=(Burst){p,0.001f,0};
}
static void update_bursts(float dt){
 for(int i=0;i<32;i++)if(bursts[i].age>0){bursts[i].age+=dt;if(bursts[i].age>=0.52f)bursts[i].age=0;}
 for(int i=0;i<BLAST_SLOTS;i++)if(blasts[i].age>0){
  blasts[i].age+=dt;if(recon_blast_frame(blasts[i].age)<0)blasts[i].age=0;
 }
}
static void draw_blasts(void){
 if(!blast_ready)return;
 for(int i=0;i<BLAST_SLOTS;i++)if(blasts[i].age>0){
  int frame=recon_blast_frame(blasts[i].age);
  if(frame<0||frame>=BLAST_FRAMES)continue;
  int x0=(int)blasts[i].p.x-BLAST_SIDE/2,y0=(int)blasts[i].p.y-BLAST_SIDE/2;
  for(int y=0;y<BLAST_SIDE;y++){
   int yy=y0+y;if(yy<clip_y0||yy>=clip_y1)continue;
   for(int x=0;x<BLAST_SIDE;x++){
    int xx=x0+x;if(xx<clip_x0||xx>=clip_x1)continue;
    uint32_t src=blast_art[frame][y*BLAST_SIDE+x];
    if(src&0xffffffu){
     uint32_t *dst=fb+yy*VIEW_W+xx;
     *dst=render_add_rgb(*dst,src);
    }
   }
  }
 }
}
static void draw_special(const uint32_t *src,int size,int cx,int cy){
 rgba_blit(src,size,size,cx-size/2,cy-size/2);
}
static void draw_bursts(void){
 for(int i=0;i<32;i++)if(bursts[i].age>0){
  if(bursts[i].sparkle&&sparkle_ready){
   int f=clampi((int)(bursts[i].age*12),0,5);
   draw_special(sparkle_art[f],10,(int)bursts[i].p.x,(int)bursts[i].p.y);
  }else if(burst_ready){
   int f=clampi((int)(bursts[i].age*25),0,12);
   draw_special(burst_art[f],38,(int)bursts[i].p.x,(int)bursts[i].p.y);
  }
 }
}
/* Native HUD and checkpoint format; no proprietary artwork is embedded. */
typedef struct {unsigned level,score,lives,best,life_milestone;} Progress;
struct Chain {unsigned char balls[MAX_BALL],power[MAX_BALL];int count;float head,dist[MAX_BALL],offset[MAX_BALL],power_life[MAX_BALL];unsigned spawned,combo,streak_bonus;float insert_delay;int pending_gap;};
/* Preview the first currently visible contact, using the same muzzle and
 * collision radius as the shot. This is a guide, not a future trajectory. */
static float guide_limit(const struct Chain *chains,P start,P direction){
 float limit=FROG_GUIDE_RANGE;
 for(int t=0;t<tracks;t++){
  const struct Chain *chain=&chains[t];
  for(int j=0;j<chain->count;j++){
   float d=chain->dist[j]+chain->offset[j];
   if(!chain_track_visible(hidden[t],pn[t],d))continue;
   P target=chain_track_point(path[t],pn[t],d);
   limit=frog_guide_hit(start,direction,target,limit);
  }
 }
 return limit;
}
static void draw_guide(const struct Chain *chains,P start,P direction,int color){
 float limit=guide_limit(chains,start,direction);
 for(int d=7;d<limit;d+=6){
  int x=(int)(start.x+direction.x*d),y=(int)(start.y+direction.y*d);
  if(x<ORIGINAL_X+3||x>=ORIGINAL_X+ORIGINAL_W-3||y<ORIGINAL_Y+3||y>=ORIGINAL_Y+ORIGINAL_H-3)break;
  if(aim_ready&&color>=0&&color<6)rgba_blit(aim_dot[color],7,7,x-3,y-3);
  else disc(x,y,1,0xffffff,200);
 }
}
static unsigned remaining_colors(const struct Chain *chains,int count){
 unsigned mask=0;
 for(int t=0;t<count;t++)mask|=chain_color_mask(chains[t].balls,chains[t].count,stage_colors);
 return mask;
}
static int ammo_color(unsigned mask){
 return (int)chain_choose_color(mask,stage_colors,random_draw());
}
static void refresh_ammo(unsigned mask,int *loaded,int *next){
 if(!mask)return;
 if(!(mask&(1u<<*loaded)))*loaded=ammo_color(mask);
 if(!(mask&(1u<<*next)))*next=ammo_color(mask);
}
typedef struct {
 unsigned level,start_score,lives,score,random_seed,clear_distance,destroyed_points,streak;
 int tracks,zuma,gap_shot,loaded,next,shot,sc;
 float slow,reverse,accuracy,jewel_wait,jewel_life,fire_age,stage_age,angle;
 P jewel,projectile,vel;
 struct Chain chains[2];
} Resume;
static int in_range(float x,float lo,float hi){return x>=lo&&x<=hi;}
static int resume_valid(const Resume *r,unsigned level,unsigned start_score,unsigned lives){
 if(r->level!=level||r->start_score!=start_score||r->lives!=lives||r->score<start_score||!r->random_seed||r->tracks!=tracks)return 0;
 if(r->zuma<0||r->zuma>1||r->gap_shot<0||r->gap_shot>1||r->shot<0||r->shot>1||r->streak>10)return 0;
 if(r->loaded<0||(unsigned)r->loaded>=stage_colors||r->next<0||(unsigned)r->next>=stage_colors||r->sc<0||(unsigned)r->sc>=stage_colors)return 0;
 if(!in_range(r->slow,0,SLOW_SECONDS)||!in_range(r->reverse,0,REVERSE_SECONDS)||!in_range(r->accuracy,0,ACCURACY_SECONDS)
  ||!in_range(r->jewel_wait,0,18)||!in_range(r->jewel_life,-1,6)||!in_range(r->fire_age,0,1)||!in_range(r->stage_age,0,1)||!in_range(r->angle,-PI,PI))return 0;
 if(!in_range(r->jewel.x,-1000,1000)||!in_range(r->jewel.y,-1000,1000)||!in_range(r->projectile.x,-1000,1000)||!in_range(r->projectile.y,-1000,1000)
  ||!in_range(r->vel.x,-400,400)||!in_range(r->vel.y,-400,400))return 0;
 for(int t=0;t<tracks;t++){
  const struct Chain *c=&r->chains[t];
  if(c->count<0||c->count>MAX_BALL||!in_range(c->head,-8192,MAX_PATH+100)||!in_range(c->insert_delay,0,1)||c->pending_gap<0||c->pending_gap>1||c->combo>MAX_BALL)return 0;
  if(c->count&& !in_range(c->head-c->dist[0],-0.05f,0.05f))return 0;
  for(int j=0;j<c->count;j++){
   if(j&&c->dist[j-1]-c->dist[j]<19.9f)return 0;
   if(c->balls[j]>=stage_colors||c->power[j]>BOMB||!in_range(c->dist[j],-8192,MAX_PATH+100)||!in_range(c->offset[j],-8192,8192)||!in_range(c->power_life[j],-1,POWER_LIFETIME))return 0;
  }
 }
 return 1;
}
/* Preserve the old six-word checkpoint prefix for upgrade/downgrade.
 * A checked record contains either that prefix or prefix + full Resume.
 * Only a legacy primary checkpoint may consult the old separate resume. */
typedef struct {unsigned v[6];Resume snapshot;} AdventureRecord;
static Resume loaded_snapshot;
static int snapshot_present;
static int progress_decode(const AdventureRecord *record,unsigned n,int checked,Progress *out){
 const unsigned *v=record->v;
 if(n!=sizeof record->v&&!( !checked&&n==5*sizeof(unsigned))&&
    !(checked&&n==sizeof *record))return 0;
 if(v[0]!=0x5a554d31u||v[1]>=LEVEL_COUNT||v[3]<1||v[3]>99)return 0;
 *out=(Progress){v[1],v[2],v[3],v[4],v[2]/50000u};
 if(n>=sizeof record->v){
  if(v[5]<out->life_milestone||v[5]>85899u){if(checked)return 0;}
  else out->life_milestone=v[5];
 }
 return 1;
}
static Progress progress_load(void){
 Progress p={0,0,3,0,0};AdventureRecord rec={0};int checked=0;
 snapshot_present=0;
 unsigned n=record_read("zuma.save",&rec,sizeof rec,&checked);
 if(progress_decode(&rec,n,checked,&p)){
  if(checked&&n==sizeof rec){loaded_snapshot=rec.snapshot;snapshot_present=1;}
  else if(!checked&&resume_read("zuma.resume",&loaded_snapshot,sizeof loaded_snapshot))snapshot_present=1;
  return p;
 }
 memset(&rec,0,sizeof rec);
 n=record_read("zuma.save.bak",&rec,sizeof rec,&checked);
 if(checked&&n==sizeof rec.v&&progress_decode(&rec,n,checked,&p)){
  logf_("Recovered stage checkpoint from zuma.save.bak");return p;
 }
 if(access("zuma.save",F_OK)==0)logf_("Checkpoint invalid; no valid backup");
 return (Progress){0,0,3,0,0};
}
static int progress_commit(Progress p,const Resume *snapshot){
 AdventureRecord rec={0};
 rec.v[0]=0x5a554d31u;rec.v[1]=p.level;rec.v[2]=p.score;rec.v[3]=p.lives;
 rec.v[4]=p.best;rec.v[5]=p.life_milestone;
 if(snapshot)rec.snapshot=*snapshot;
 unsigned n=snapshot?sizeof rec:sizeof rec.v;
 if(!record_write("zuma.save","zuma.save.tmp",&rec,n)){
  logf_("Checkpoint write failed; previous committed save retained");return 0;
 }
 /* Never fall back to an old separate resume once the primary is checked.
  * The backup stores only stage-start progress, never an older live chain. */
 unlink("zuma.resume");
 if(!record_write("zuma.save.bak","zuma.save.bak.tmp",rec.v,sizeof rec.v))
  logf_("Checkpoint backup write failed");
 snapshot_present=0;
 return 1;
}
static void progress_save(Progress p){(void)progress_commit(p,0);}
/* Unlocks survive game over and do not alter the adventure checkpoint. */
static unsigned unlocked;
static void unlock_load(unsigned current){
 unsigned v[2];int checked;
 unlocked=current;
 if(record_read("zuma.unlock",v,sizeof v,&checked)==sizeof v&&v[0]==0x5a554c31u&&v[1]<LEVEL_COUNT&&v[1]>unlocked)unlocked=v[1];
}
static void unlock_stage(unsigned index){
 if(index>=LEVEL_COUNT||index<=unlocked)return;
 unlocked=index;
 unsigned v[]={0x5a554c31u,unlocked};
 if(!record_write("zuma.unlock","zuma.unlock.tmp",v,sizeof v))logf_("Unlock write failed");
}
/* HUD art is decoded once from the original archives. No embedded art. */
typedef struct {uint32_t px[24*36];unsigned w,h;} Digit;
static Digit digits[11];
static uint32_t frame_art[320*25],frame_bottom[320*11],frame_left[16*204],frame_right[15*204],meter_art[50*13],meter_empty[50*13],life_art[15*13];
static uint32_t last_life_art[50*11],level_art[75*38];
static int hud_ready;
static int load_exact(Resource bank,unsigned id,uint32_t *out,unsigned w,unsigned h){
 unsigned aw,ah;return ro_sprite(bank,id,out,w*h,&aw,&ah)&&aw==w&&ah==h;
}
static int load_hud(Zip *z){
 unsigned n=0;Resource bank;uint8_t *p=zip_read(z,"zuma_game.ro",&n);
 int ok=p&&ro_get(p,n,"aBST",7,&bank);
 for(unsigned i=0;i<11&&ok;i++)
  ok=ro_sprite(bank,489+i,digits[i].px,24*36,&digits[i].w,&digits[i].h)&&digits[i].h==36;
 ok=ok&&ro_get(p,n,"aBST",12,&bank)&&load_exact(bank,409,life_art,15,13)&&load_exact(bank,410,meter_art,50,13)&&load_exact(bank,411,meter_empty,50,13);
 free(p);
 p=zip_read(z,"zuma_title.ro",&n);
 ok=ok&&p&&ro_get(p,n,"aBST",1,&bank)&&load_exact(bank,527,frame_art,320,25)&&load_exact(bank,528,frame_bottom,320,11)&&ro_get(p,n,"aBST",2,&bank)&&load_exact(bank,529,frame_left,16,204)&&load_exact(bank,530,frame_right,15,204);
 free(p);
 p=zip_read(z,"zuma_graphictext_enUS.ro",&n);
 ok=ok&&p&&ro_get(p,n,"aBST",1,&bank)&&load_exact(bank,520,last_life_art,50,11)&&load_exact(bank,488,level_art,75,38);
 free(p);
 hud_ready=ok;logf_("Original HUD: %s",ok?"loaded":"unavailable");return ok;
}
static void hud_blit(const uint32_t *src,int w,int h,int x,int y,int dw,int dh,int clipw){
 for(int yy=0;yy<dh;yy++)for(int xx=0;xx<dw&&xx<clipw;xx++){
  uint32_t v=src[(yy*h/dh)*w+xx*w/dw];unsigned alpha=v>>24;
  if(alpha)pixel(x+xx,y+yy,v,alpha+(alpha==255));
 }
}
static void number_alpha(unsigned n,int x,int y,int opacity){
 unsigned d[10];int k=0;
 do{d[k++]=n%10;n/=10;}while(n&&k<10);
 while(k){const Digit *g=&digits[d[--k]];int w=(int)(g->w+2)/3;for(int yy=0;yy<12;yy++)for(int xx=0;xx<w;xx++){
 uint32_t v=g->px[(yy*3)*g->w+xx*g->w/w];unsigned alpha=v>>24;
 if(alpha)pixel(x+xx,y+yy,v,(alpha+(alpha==255))*opacity/256);
 }
 x+=w+1;}
}
static void number(unsigned n,int x,int y){number_alpha(n,x,y,256);}
typedef struct {P p;unsigned points;float age;} ScorePop;
static ScorePop pops[12];
static unsigned pop_cursor;
static void score_pop(P p,unsigned points){pops[pop_cursor++%12]=(ScorePop){p,points,0.001f};}
static void score_update(float dt){for(int i=0;i<12;i++)if(pops[i].age>0){pops[i].age+=dt;if(pops[i].age>=1.0f)pops[i].age=0;}}
static void score_draw(void){for(int i=0;i<12;i++)if(pops[i].age>0){
 ScorePop *p=&pops[i];
 number_alpha(p->points,clampi((int)p->p.x-12,8,315),clampi((int)(p->p.y-12-24*p->age),44,294),(int)(256*(1-p->age)));
}}
static void original_blit(const uint32_t *art,int w,int h,int x,int y){
 int dx=original_x(x),dy=original_y(y);
 int dw=original_x(x+w)-dx,dh=original_y(y+h)-dy;
 hud_blit(art,w,h,dx,dy,dw,dh,dw);
}
static int number_width(unsigned value){
 int width=0;
 do{width+=(int)(digits[value%10].w+2)/3+1;value/=10;}while(value);
 return width;
}
/* Static strips: precompute nearest-neighbor samples once. Blending and
 * layering still occur at the same point in the render order. */
static uint32_t scaled_frame_top[352*28],scaled_frame_bottom[352*13],scaled_frame_left[18*225],scaled_frame_right[18*225];
static int frame_cache_ready;
static void frame_cache_init(void){
 render_scale(scaled_frame_top,ORIGINAL_W,original_y(25)-original_y(0),frame_art,320,25);
 render_scale(scaled_frame_bottom,ORIGINAL_W,original_y(240)-original_y(229),frame_bottom,320,11);
 render_scale(scaled_frame_left,original_x(16)-original_x(0),original_y(229)-original_y(25),frame_left,16,204);
 render_scale(scaled_frame_right,original_x(320)-original_x(305),original_y(229)-original_y(25),frame_right,15,204);
 frame_cache_ready=1;
}
static void original_frame(void){
 if(!frame_cache_ready)frame_cache_init();
 rgba_blit(scaled_frame_left,original_x(16)-original_x(0),original_y(229)-original_y(25),original_x(0),original_y(25));
 rgba_blit(scaled_frame_right,original_x(320)-original_x(305),original_y(229)-original_y(25),original_x(305),original_y(25));
 rgba_blit(scaled_frame_bottom,ORIGINAL_W,original_y(240)-original_y(229),original_x(0),original_y(229));
 rgba_blit(scaled_frame_top,ORIGINAL_W,original_y(25)-original_y(0),original_x(0),original_y(0));
}
static void hud(unsigned score,unsigned level,unsigned lives,unsigned earned,unsigned goal){
 if(!hud_ready)return;
 original_frame();
 /* Original iPod HUD order: lives, stage, score, meter. */
 if(lives==1)original_blit(last_life_art,50,11,15,3);
 else if(lives>3){original_blit(life_art,15,13,15,2);number(lives,original_x(33),original_y(2));}
 else for(unsigned i=0;i<lives&&i<3;i++)original_blit(life_art,15,13,15+(int)i*15,2);
 unsigned id=stages[level].id,temple=id/10,stage=id%10;
 int x=original_x(108)-(number_width(temple)+9+number_width(stage))/2;
 number(temple,x,original_y(1));
 x+=number_width(temple);
 hud_blit(digits[10].px,(int)digits[10].w,36,x,original_y(1),8,12,8);
 number(stage,x+9,original_y(1));
 number(score,original_x(214)-number_width(score),original_y(1));
 int mx=original_x(235),my=original_y(2),mw=original_x(285)-mx,mh=original_y(15)-my;
 hud_blit(meter_empty,50,13,mx,my,mw,mh,mw);
 hud_blit(meter_art,50,13,mx,my,mw,mh,zuma_meter_width(earned,goal,(unsigned)mw));
}
/* Original menu button art: bank 2 contains separate labels and stone plates. */
typedef struct {uint32_t plate[120*46],label[120*46];unsigned h;} MenuArt;
static MenuArt menu_art[6];
static uint32_t stage_letters[5][19*40];
static const int stage_letter_width[]={18,13,19,18,15};
static int stage_letters_ready;
static uint32_t title_bg[ORIGINAL_W*ORIGINAL_H],dialog_bg[ORIGINAL_W*ORIGINAL_H],original_buttons[3][83*24],original_buttons_idle[3][83*24],instructions_art[240*21],dialog_crest[76*68],gameover_art[240*20],scores_art[240*21],complete_art[240*40],victory_art[240*26],stats_art[240*20],credits_art[240*20];
enum {TITLE_X=ORIGINAL_X,TITLE_Y=ORIGINAL_Y,TITLE_W=ORIGINAL_W,TITLE_H=ORIGINAL_H};
static const int menu_rows[]={23,58,87,114,143,176};
static int menu_x(int x){return TITLE_X+x*TITLE_W/320;}
static int menu_y(int y){return TITLE_Y+y*TITLE_H/240;}
static int menu_exact(Resource bank,unsigned id,uint32_t *out,unsigned w,unsigned h){
 unsigned aw,ah;return ro_sprite_menu(bank,id,out,w*h,&aw,&ah)&&aw==w&&ah==h;
}
static int menu_load(Zip *z){
 unsigned n=0;Resource bank,r;uint8_t *p=zip_read(z,"zuma_graphictext_enUS.ro",&n);
 static const unsigned heights[]={37,30,28,33,43,46};
 int ok=p&&ro_get(p,n,"aBST",2,&bank);
 for(unsigned i=0;i<6&&ok;i++){
  menu_art[i].h=heights[i];
  ok=menu_exact(bank,437+2*i,menu_art[i].plate,120,heights[i])&&menu_exact(bank,436+2*i,menu_art[i].label,120,heights[i]);
 }
 ok=ok&&ro_get(p,n,"aBST",1,&bank)&&menu_exact(bank,453,original_buttons[0],83,24)&&menu_exact(bank,451,original_buttons[1],83,24)&&menu_exact(bank,465,original_buttons[2],83,24)&&menu_exact(bank,452,original_buttons_idle[0],83,24)&&menu_exact(bank,450,original_buttons_idle[1],83,24)&&menu_exact(bank,464,original_buttons_idle[2],83,24)&&menu_exact(bank,456,instructions_art,240,21)&&menu_exact(bank,417,dialog_crest,76,68)&&menu_exact(bank,457,gameover_art,240,20)&&menu_exact(bank,454,scores_art,240,21)&&menu_exact(bank,505,complete_art,240,40)&&menu_exact(bank,459,victory_art,240,26)&&menu_exact(bank,455,stats_art,240,20)&&menu_exact(bank,458,credits_art,240,20);
 stage_letters_ready=ok;
 for(unsigned i=0;i<5&&stage_letters_ready;i++)
  stage_letters_ready=menu_exact(bank,500+i,stage_letters[i],(unsigned)stage_letter_width[i],40);
 free(p);p=zip_read(z,"zuma_title.ro",&n);
 ok=ok&&p&&ro_get(p,n,"aPLN",1,&r)&&r.size==532+320*240*2;
 if(ok)for(int y=0;y<TITLE_H;y++)for(int x=0;x<TITLE_W;x++){
  const uint8_t *s=r.data+532+2*((y*240/TITLE_H)*320+x*320/TITLE_W);unsigned v=((unsigned)s[0]<<8)|s[1];
  title_bg[y*TITLE_W+x]=(((v>>12)&15)*17<<16)|(((v>>8)&15)*17<<8)|(((v>>4)&15)*17);
 }
 ok=ok&&ro_get(p,n,"aPLN",2,&r)&&r.size==532+320*240*2;
 if(ok)for(int y=0;y<TITLE_H;y++)for(int x=0;x<TITLE_W;x++){
  const uint8_t *s=r.data+532+2*((y*240/TITLE_H)*320+x*320/TITLE_W);unsigned v=((unsigned)s[0]<<8)|s[1];
  dialog_bg[y*TITLE_W+x]=(((v>>12)&15)*17<<16)|(((v>>8)&15)*17<<8)|(((v>>4)&15)*17);
 }
 free(p);logf_("Original menu artwork: %s",ok?"loaded":"unavailable");return ok;
}
static void menu_background(const uint32_t *src){
 render_place(fb,VIEW_W,VIEW_H,src,TITLE_W,TITLE_H,TITLE_X,TITLE_Y);
}
static void menu_button(unsigned id,int row,int selected,int title){
 const MenuArt *m=&menu_art[id];
 if(title){
  int x=menu_x(200),y=menu_y(menu_rows[id]);
  int w=menu_x(320)-x,h=menu_y(menu_rows[id]+(int)m->h)-y;
  if(selected)hud_blit(m->plate,120,(int)m->h,x,y,w,h,w);
  hud_blit(m->label,120,(int)m->h,x,y,w,h,w);
 }else{
  int y=112+row*48;
  rect(107,y,161,38,selected?0x56364f:0x304c43,245);
  rect_frame(107,y,161,38,selected?0xd9ac53:0x7a8e73,256);
  hud_blit(m->label,120,(int)m->h,127,y+3,120,32,120);
 }
}
/* Returns an action index, or -1 on Back/termination. */
static int menu_choose(const unsigned *ids,int n,int title){
 int selected=0,wheel=0,dirty=1;
 while(!quit_asked()){
  music_poll();
  if(dirty){
   if(title){
    menu_background(title_bg);
   }else {memcpy(fb,bg,sizeof bg);darken(170);}
   for(int i=0;i<n;i++)menu_button(ids[i],i,i==selected,title);
   present(fb);dirty=0;
  }
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   if(k=='w'||k=='n'){int step=k=='n'?a:wheel_menu_step(&wheel,a,menu_wheel_threshold);if(step){selected=(selected+step%n+n)%n;dirty=1;}}
   if(k=='k'&&a){
    if(b==K_RETURN)return -1;
    if(title&&music_menu_key(b))continue;
    if(b==K_PREV||b==K_NEXT){selected=(selected+(b==K_PREV?n-1:1))%n;dirty=1;}
    if(b==K_CENTRE){effect(BUTTON);return selected;}
   }
   if(k=='t'&&a=='d')for(int i=0;i<n;i++){
    int x=title?menu_x(200):107,y=title?menu_y(menu_rows[ids[i]]):112+i*48;
    int right=title?menu_x(320):268,bottom=title?menu_y(menu_rows[ids[i]]+(int)menu_art[ids[i]].h):y+38;
    if(b>=x&&b<right&&c>=y&&c<bottom){effect(BUTTON);return i;}
   }
  }
  sleep_us(20000);
 }
 return -1;
}
static void wait_key(void);
/* The missing landscape is a reconstructed background. Original shrine,
 * foliage and illuminated door art is read from the IPG, not redistributed.
 * The layout and door mapping are inferred from the supplied iPod footage. */
static void temple_draw(unsigned temple,int lit){
 memset(fb,0,VIEW_W*VIEW_H*sizeof *fb);
 original_blit(temple_backdrop,320,240,0,0);
 original_blit(temple_left,108,77,-18,143);
 original_blit(temple_right,113,81,231,139);
 unsigned group=temple<=3?0:1;
 if(group)original_blit(temple_idol,137,116,91,100);
 /* Coordinates fitted to the original sprite openings; first facade
  * is reconstructed from the user's footage. */
 static const int door_x[2][3]={{111,147,184},{113,147,184}};
 static const int door_y[2][3]={{158,145,159},{116,116,116}};
 for(unsigned i=0;i<3;i++){
  unsigned state=recon_door_state(temple,i,lit);
  original_blit(temple_doors[state][group][i],(int)door_w[group][i],(int)door_h[group][i],door_x[group][i],door_y[group][i]);
 }
 int x=original_x(4),y=original_y(218),w=original_x(316)-x,h=original_y(238)-y;
 rect(x,y,w,h,0x23343e,256);rect_frame(x,y,w,h,0xc58d82,256);
 char label[96];snprintf(label,sizeof label,F("LEVEL %u"),temple);
 dlabel(label,187,original_y(209),150,1,0xffdc78);
 if(temple==1)dlabel("TEMPLE OF ZUKULKAN",187,original_y(224),280,1,0xffdc78);
 else{
  snprintf(label,sizeof label,F("TEMPLE %u"),temple);
  dlabel(label,187,original_y(224),280,1,0xffdc78);
 }
 dlabel("PRESS CENTRE TO ENTER",187,original_y(6),300,1,0xffdc78);
}
/* Returns zero on Back or quit; the caller has already checkpointed the stage. */
static int temple_intro(unsigned temple){
 if(!temple_ready)return 1;
 temple_backdrop=malloc((unsigned)RECON_W*RECON_H*sizeof *temple_backdrop);
 if(!temple_backdrop){logf_("Temple: insufficient memory; using stage intro");return 1;}
 recon_temple(temple_backdrop);
 if(temple<=3)recon_first_shrine(temple_backdrop);
 uint64_t start=now_us();
 int previous=-1;
 while(!quit_asked()){
  music_poll();
  int lit=(now_us()-start)%800000u<500000u;
  if(lit!=previous){temple_draw(temple,lit);present(fb);previous=lit;}
  int k,d,b,c;
  while(next_event(&k,&d,&b,&c)){
   if(k=='k'&&d&&b==K_RETURN){free(temple_backdrop);temple_backdrop=0;return 0;}
   if((k=='k'&&d&&b==K_CENTRE)||(k=='t'&&d=='d'&&b>=ORIGINAL_X&&b<ORIGINAL_X+ORIGINAL_W&&c>=ORIGINAL_Y&&c<ORIGINAL_Y+ORIGINAL_H)){
    effect(BUTTON);temple_draw(temple,1);present(fb);free(temple_backdrop);temple_backdrop=0;return 1;
   }
  }
  sleep_us(20000);
 }
 free(temple_backdrop);temple_backdrop=0;return 0;
}
static void stage_intro(unsigned level,unsigned score,unsigned lives,unsigned goal){
 uint64_t start=now_us();
 /* The original temple landscape has not been recovered. Present the actual
  * stage map and localized LEVEL lettering; this transition is reconstructed. */
 memcpy(fb,bg,sizeof bg);
 for(active_track=0;active_track<tracks;active_track++){
  P end=pos(pn[active_track]-1);
  if(skull_ring_ready)rotated_art(skull_ring,44,(int)end.x,(int)end.y,0);
  rotated_art(skull_art[0],44,(int)end.x,(int)end.y,0);
 }
 rotated_art(frog_art[0],52,(int)frog.x,(int)frog.y,-PI/2);
 hud(score,level,lives,0,goal);
 darken(96);
 unsigned id=stages[level].id,temple=id/10,stage=id%10;
 original_blit(level_art,75,38,92,83);
 int x=original_x(174),y=original_y(94);
 number(temple,x,y);x+=number_width(temple);
 hud_blit(digits[10].px,(int)digits[10].w,36,x,y,8,12,8);
 number(stage,x+9,y);
 present(fb);
 while(!quit_asked()&&now_us()-start<1200000u){
  music_poll();
  int k,d,b,c;
  while(next_event(&k,&d,&b,&c))if(k=='k'&&d&&(b==K_CENTRE||b==K_RETURN))return;
  sleep_us(20000);
 }
}
/* The manual says a life is lost when balls reach the skull. Use the
 * actual skull frames and chain geometry, but the swallow timing is inferred. */
static void stage_loss_screen(const struct Chain *chains,unsigned level,unsigned score,unsigned lives,unsigned earned,unsigned goal){
 uint64_t start=now_us();
 int last_frame=-1;
 while(!quit_asked()){
  uint64_t elapsed=now_us()-start;
  if(elapsed>=1600000u)return;
  int frame=(int)(elapsed/40000u);
  if(frame!=last_frame){
   last_frame=frame;
   memcpy(fb,bg,sizeof bg);
   for(active_track=0;active_track<tracks;active_track++){
    P end=pos(pn[active_track]-1);
    if(skull_ring_ready)rotated_art(skull_ring,44,(int)end.x,(int)end.y,0);
    const struct Chain *c=&chains[active_track];
    float advance=(float)(unsigned)elapsed/1600000.0f*(pn[active_track]+MAX_BALL*20);
    for(int j=c->count-1;j>=0;j--){
     float d=c->dist[j]+advance;
     if(d<0||d>=pn[active_track]||covered(d))continue;
     P p=pos(d);roll_frame=(unsigned)(d/2);
     marble_shadow((int)p.x,(int)p.y);marble((int)p.x,(int)p.y,c->balls[j]);
    }
    unsigned pose=skull_frames?(unsigned)frame%skull_frames:0;
    rotated_art(skull_art[pose],44,(int)end.x,(int)end.y,0);
   }
   rotated_art(frog_art[0],52,(int)frog.x,(int)frog.y,-PI/2);
   hud(score,level,lives,earned,goal);
   present(fb);
  }
  int k,d,b,c;
  while(next_event(&k,&d,&b,&c))if(k=='k'&&d&&(b==K_RETURN||b==K_CENTRE))return;
  sleep_us(10000);
 }
}
static void stage_complete_screen(unsigned score){
 /* Keep the completed original map visible and use the actual localized
  * S T A G E and COMPLETE sprites. Sequence timing/layout is reconstructed. */
 unsigned age=0;
 uint64_t start=now_us();
 for(;;){
  if(quit_asked())return;
  unsigned next_age=(unsigned)(now_us()-start)/90000u;
  if(next_age>6)next_age=6;
  if(!age||next_age+1!=age){
   unsigned delta=age?next_age+1-age:0;
   age=next_age+1;
   update_bursts(delta*0.09f);
   memcpy(fb,bg,sizeof bg);
   for(active_track=0;active_track<tracks;active_track++){
    P end=pos(pn[active_track]-1);
    if(skull_ring_ready)rotated_art(skull_ring,44,(int)end.x,(int)end.y,0);
    rotated_art(skull_art[0],44,(int)end.x,(int)end.y,0);
   }
   rotated_art(frog_art[0],52,(int)frog.x,(int)frog.y,-PI/2);
   draw_bursts();draw_blasts();original_frame();darken(90);
   if(stage_letters_ready){
    int x=118;
    for(unsigned i=0;i<5;i++){
     if(i<next_age)original_blit(stage_letters[i],stage_letter_width[i],40,x,65);
     x+=stage_letter_width[i]+2;
    }
   }
   if(next_age>=5||!stage_letters_ready)original_blit(complete_art,240,40,40,110);
   if(next_age>=6){
    number(score,187-number_width(score)/2,202);
    original_blit(original_buttons[0],83,24,119,179);
   }
   present(fb);
  }
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   if(k=='k'&&a&&b==K_RETURN)return;
   if(next_age>=6&&((k=='k'&&a&&b==K_CENTRE)||(k=='t'&&a=='d'&&b>=original_x(119)&&b<original_x(202)&&c>=original_y(179)&&c<original_y(203))))return;
  }
  sleep_us(20000);
 }
}
static void summary_screen(const uint32_t *art,int h,unsigned score){
 menu_background(dialog_bg);darken(120);
 hud_blit(art,240,h,67,100,240,h,240);
 number(score,187-number_width(score)/2,160);hud_blit(original_buttons[2],83,24,146,238,83,24,83);present(fb);wait_key();
}
/* The original manual depicts a stone-framed green dialog with yellow text
 * and purple selected buttons. Exact original layout code is unavailable.
 * Use original secondary background and button resources instead of title art. */
static void dialog_panel(void){
 menu_background(dialog_bg);darken(100);
 rect(43,47,289,226,0x342e22,256);
 rect_frame(43,47,289,226,0xd09854,256);
 rect(46,50,283,220,0x9b9884,256);
 /* Small stone blocks and bevels follow the manual's dialog border. */
 for(int x=49;x<327;x+=13){
  rect(x,51,1,8,0x777866,256);rect(x,261,1,8,0x777866,256);
 }
 for(int y=60;y<260;y+=12){
  rect(47,y,8,1,0x777866,256);rect(320,y,8,1,0x777866,256);
 }
 rect_frame(48,52,279,216,0xd6c6a7,256);
 rect(56,60,263,200,0x454f39,256);
 rect_frame(56,60,263,200,0x303b29,256);
 static const int corners[4][2]={{45,49},{315,49},{45,256},{315,256}};
 for(int i=0;i<4;i++){
  rect(corners[i][0],corners[i][1],15,15,0xaaa48e,256);
  rect_frame(corners[i][0],corners[i][1],15,15,0xe0cba9,256);
 }
 hud_blit(dialog_crest,76,68,153,26,68,61,68);
}
static void dlabel(const char *s,int cx,int y,int max_width,int scale,uint32_t color){
 if(say(fb,VIEW_W,VIEW_H,s,cx,scale>1?y:y-1,scale>1?20:max_width>=236?13:11,max_width,color,0x181c12))return;
 dialog_text(fb,VIEW_W,VIEW_H,s,cx,y,max_width,scale,color);
}
static void dialog_button(int id,int cx,int y,int selected){
 hud_blit(selected?original_buttons[id]:original_buttons_idle[id],83,24,cx-41,y,83,24,83);
}
static int button_hit(int cx,int y,int x,int yy){
 return dialog_contains((DialogRect){cx-41,y,83,24},x,yy);
}
static void credits_screen(void){
 dialog_panel();
 hud_blit(credits_art,240,20,67,84,240,20,240);
 dialog_text(fb,VIEW_W,VIEW_H,"ZUMA",187,119,236,2,0xffdf7a);
 dlabel("POPCAP GAMES, INC.",187,148,236,2,0xe9d9a4);
 dlabel("CO-DEVELOPED BY ASTRAWARE",187,175,236,1,0xe9d9a4);
 dlabel("Q2 NATIVE PORT",187,200,236,1,0xe9d9a4);
 dialog_button(2,187,236,1);
 present(fb);
 while(!quit_asked()){
  music_poll();
  int k,d,x,y;
  while(next_event(&k,&d,&x,&y))
   if((k=='k'&&d&&(x==K_CENTRE||x==K_RETURN))||(k=='t'&&d=='d'&&button_hit(187,236,x,y)))return;
  sleep_us(20000);
 }
}
static void victory_screen(unsigned score){
 uint64_t start=now_us();
 int previous=-1;
 while(!quit_asked()){
  music_poll();
  unsigned elapsed=(unsigned)(now_us()-start);
  int phase=elapsed<600000u?0:elapsed<1200000u?1:2;
  if(phase!=previous){
   dialog_panel();
   hud_blit(victory_art,240,26,67,80,240,26,240);
   if(phase>=1){
    hud_blit(stats_art,240,20,67,119,240,20,240);
    number(score,187-number_width(score)/2,158);
   }
   if(phase>=2){dialog_button(1,187,236,1);}
   present(fb);previous=phase;
  }
  int k,d,x,y;
  while(next_event(&k,&d,&x,&y)){
   if(k=='k'&&d&&x==K_RETURN)return;
   if(phase==2&&((k=='k'&&d&&x==K_CENTRE)||(k=='t'&&d=='d'&&button_hit(187,236,x,y)))){
    effect(BUTTON);credits_screen();return;
   }
  }
  sleep_us(20000);
 }
}
static int choice_at(const char *title,const char *const *rows,int n,int initial){
 if(n<1||n>6)return -1;
 int selected=clampi(initial,0,n-1),wheel=0,dirty=1;
 int pause_menu=!strcmp(title,"PAUSE");
 while(!quit_asked()){
  music_poll();
  if(dirty){
   dialog_panel();
   dlabel(title,187,87,242,2,0xf5d77e);
   for(int j=0;j<n;j++){
    DialogRect r=dialog_row(n,j);int active=j==selected;
    if(active){
     rect(r.x,r.y,r.w,r.h,0x674084,256);
     rect_frame(r.x,r.y,r.w,r.h,0xc3b198,256);
     rect(r.x+2,r.y+2,r.w-4,1,0xa475af,256);
    }
    int scale=dialog_text_scale(rows[j],r.w-12,2);
    dlabel(rows[j],187,r.y+(r.h-7*scale)/2,r.w-12,scale,active?0xffe3a0:0xf5d77e);
   }
   present(fb);dirty=0;
  }
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   int step=0;
   if(k=='n')step=a;
   if(k=='w')step=wheel_menu_step(&wheel,a,menu_wheel_threshold);
   if(k=='k'&&a){
    if(b==K_RETURN)return -1;
    if(pause_menu&&music_menu_key(b))continue;
    if(b==K_CENTRE){effect(BUTTON);return selected;}
    if(b==K_PREV)step=-1;
    if(b==K_NEXT)step=1;
   }
   if(k=='t'&&a=='d'){
    int row=dialog_pick_row(n,b,c);
    if(row>=0){effect(BUTTON);return row;}
   }
   if(step){selected=(selected+step%n+n)%n;dirty=1;}
  }
  sleep_us(20000);
 }
 return -1;
}
static int choice(const char *title,const char *const *rows,int n){return choice_at(title,rows,n,0);}
static int pick_stage(Zip *z){
 unsigned temple=stages[0].id/10,index=0;int wheel=0,dirty=1;
 while(!quit_asked()){
  music_poll();
  if(dirty){
   if(!load(z,(int)index))return -1;
   memcpy(fb,bg,sizeof bg);darken(80);
   original_frame();
   hud_blit(level_art,75,38,135,17,25,13,25);
   number(stages[index].id,165,18);
   number(temple,235,18);
   number(challenge_best[index],140,290);
   present(fb);dirty=0;
  }
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   int step=0;
   if(k=='n')step=a;
   if(k=='w'){step=wheel_menu_step(&wheel,a,menu_wheel_threshold);}
   if(k=='k'&&a){
    if(b==K_RETURN)return -1;
    if(b==K_CENTRE){effect(BUTTON);return (int)index;}
    if(b==K_PREV||b==K_NEXT){
     unsigned old=temple;
     if(b==K_NEXT){while(index<unlocked&&stages[index].id/10==old)index++;}
     else if(index){while(index&&stages[index].id/10==old)index--;while(index&&stages[index-1].id/10==stages[index].id/10)index--;}
     temple=stages[index].id/10;dirty=1;
    }
   }
   if(step){int next=clampi((int)index+step,0,(int)unlocked);index=(unsigned)next;temple=stages[index].id/10;dirty=1;}
  }
  sleep_us(20000);
 }
 return -1;
}
/* 0 exits, 1 resumes/restarts adventure, 2 plays a single unlocked stage. */
static void volume_options(void){
 static const char *const rows[]={"OFF","25 PERCENT","50 PERCENT","75 PERCENT","100 PERCENT","BACK"};
 int v=choice_at("VOLUME",rows,6,dialog_volume_index(master_volume));
 if(v>=0&&v<5){master_volume=(unsigned)v*25;settings_save();music_apply();}
}
static void audio_options(void){
 static const char *const choices[]={"GAME MUSIC","SET EFFECTS VOLUME","BRIGHTNESS (SYSTEM)","BACK"};
 static const char *const volumes[]={"OFF","25 PERCENT","50 PERCENT","75 PERCENT","100 PERCENT","BACK"};
 static const unsigned values[]={0,25,50,75,100};
 while(!quit_asked()){
  int pick=choice("AUDIO SETTINGS",choices,4);
  if(pick<0||pick==3)return;
  if(pick==2){static const char *const back[]={"USE Q2 POD SETTINGS","BACK"};choice("BRIGHTNESS",back,2);continue;}
  if(pick==0){static const char *const source[]={"AUTO","OFF","ON","BACK"};int v=choice_at("GAME MUSIC",source,4,(int)music_source);if(v>=0&&v<3){music_source=(unsigned)v;music_paused=0;music_failed=-1;settings_save();music_apply();}continue;}
  int v=choice_at("EFFECTS VOLUME",volumes,6,dialog_volume_index(sfx_volume));
  if(v>=0&&v<5){sfx_volume=values[v];settings_save();effect(BUTTON);}
 }
}
/* Native help pages use the same stone-and-gold visual language as the title. */
static void help_screen(void){
 static const char *const headings[]={"HOW TO PLAY","CONTROLS","POWER UPS","SCORING"};
 static const char *const lines[][6]={
  {"MATCH THREE OR MORE","OF THE SAME COLOUR","STOP THE MARBLES","REACHING THE SKULL","FILL THE ZUMA METER","THEN CLEAR THE TRACK"},
  {"WHEEL TO AIM","CENTRE TO SHOOT","PREVIOUS / NEXT TO SWAP","TOUCH TO AIM","RETURN OR PLAY TO PAUSE",""},
  {"ACCURACY: AIM AND FIRE FASTER","BACKWARDS: BALLS ROLL BACK","BOMB: BLAST NEARBY BALLS","SLOWDOWN: ALL BALLS SLOW","",""},
  {"MATCHES EARN POINTS","CHAIN REACTIONS ADD MORE","FIVE SUCCESSFUL SHOTS","SHOOT THROUGH GAPS","HIT GOLDEN COINS",""}
 };
 int page=0,wheel=0,dirty=1;
 while(!quit_asked()){
  music_poll();
  if(dirty){
   dialog_panel();
   hud_blit(instructions_art,240,21,67,77,240,21,240);
   dlabel(headings[page],187,q2l_on()?101:104,236,q2l_on()?2:1,0xffdd58);
   if(page==2&&power_ready){
    static const unsigned power_ids[]={ACCURACY,REVERSE,BOMB,SLOW};
    static const char *const descriptions[]={"ACCURACY: AIM AND FIRE FASTER","BACKWARDS: BALLS ROLL BACK","BOMB: BLAST NEARBY BALLS","SLOWDOWN: ALL BALLS SLOW"};
    for(int i=0;i<4;i++){
     hud_blit(power_art[1][power_ids[i]-1],17,17,71,119+i*25,17,17,17);
     dlabel(descriptions[i],202,124+i*25,204,1,0xffdd58);
    }
   }else for(int i=0;i<6;i++)dlabel(lines[page][i],187,(q2l_on()?122:119)+i*17,240,q2l_on()?1:2,0xf5d77e);
   char footer[64];snprintf(footer,sizeof footer,F("PAGE %d / 4"),page+1);
   dlabel(footer,187,224,200,1,0xf5d77e);
   if(page>0)dlabel("PREV",92,244,72,1,0xe3ce9c);
   dialog_button(2,187,236,page==3);
   if(page<3)dialog_button(1,274,236,1);
   present(fb);dirty=0;
  }
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   int step=0;
   if(k=='n')step=a;
   if(k=='w'){step=wheel_menu_step(&wheel,a,menu_wheel_threshold);}
   if(k=='k'&&a){
    if(b==K_RETURN)return;
    if(b==K_PREV)step=-1;
    if(b==K_NEXT)step=1;
    if(b==K_CENTRE){if(page==3)return;step=1;}
   }
   if(k=='t'&&a=='d'){
    if(page>0&&button_hit(92,236,b,c))step=-1;
    else if(button_hit(187,236,b,c))return;
    else if(page<3&&button_hit(274,236,b,c))step=1;
   }
   if(step){page=clampi(page+step,0,3);dirty=1;effect(BUTTON);}
  }
  sleep_us(20000);
 }
}
static void gameover_screen(unsigned score,unsigned best){
 dialog_panel();
 hud_blit(gameover_art,240,20,67,79,240,20,240);
 dlabel("FINAL SCORE",187,105,236,2,0xf5d77e);
 number(score,187-number_width(score)/2,128);
 dlabel("BEST SCORE",187,167,236,2,0xf5d77e);
 number(best,187-number_width(best)/2,190);
 dialog_button(2,187,238,1);
 present(fb);
 while(!quit_asked()){
  music_poll();
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   if((k=='k'&&a&&(b==K_RETURN||b==K_CENTRE))||
      (k=='t'&&a=='d'&&button_hit(187,238,b,c))){effect(BUTTON);return;}
  }
  sleep_us(20000);
 }
}
static int title_screen(Zip *z,Progress *p){
 static const unsigned ids[]={0,1,2,3,4,5};
 static const char *const extras[]={"HIGH SCORES","CHALLENGE (Q2)","BACK"};
 for(;;){
  int pick=menu_choose(ids,6,1);
  if(pick<0||pick==5)return 0;
  if(pick==0)return 1;
  if(pick==1)volume_options();
  if(pick==2)audio_options();
  if(pick==3)help_screen();
  if(pick==4){
   int opt=choice("SCORES",extras,3);
   if(opt==0)summary_screen(scores_art,21,p->best);
   if(opt==1){int stage=pick_stage(z);if(stage>=0){p->level=(unsigned)stage;p->score=0;p->lives=1;return 2;}}
  }
 }
}
static void wait_key(void){
 while(!quit_asked()){
  music_poll();
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   if(k=='k'&&a&&(b==K_RETURN||b==K_CENTRE))return;
   if(k=='t'&&a=='d'&&b>=146&&b<229&&c>=238&&c<262)return;
  }
  sleep_us(20000);
 }
}
/* Original-style stone and jade dialog, drawn without any IPG assets.
 * Keep the recovery instructions available even when the archive is absent. */
static void ipg_error(int missing){
 clip_reset();
 fill(0x18231d);
 for(int y=24;y<296;y+=24)for(int x=16;x<359;x+=32){
  int xx=x+((y/24)&1)*16;
  rect(xx,y,30,22,0x35443a,256);
  rect_frame(xx,y,30,22,0x52604a,256);
 }
 rect(35,43,305,234,0x181b12,256);
 rect(39,47,297,226,0x9c8658,256);
 rect(44,52,287,216,0xd0b77d,256);
 rect(49,57,277,206,0x414a32,256);
 rect_frame(53,61,269,198,0x8d8255,256);
 for(int i=0;i<4;i++){
  int x=(i&1)?317:43,y=(i&2)?253:51;
  rect(x,y,14,14,0xbba879,256);
  rect_frame(x,y,14,14,0xe6d2a0,256);
 }
 for(int i=0;i<5;i++){
  static const uint32_t colors[]={0xa52b36,0x285ca3,0xc9a12c,0x397d42,0x883e91};
  int x=151+i*18;
  disc(x,76,7,0x191b13,256);
  disc(x,75,6,colors[i],256);
  disc(x-2,73,2,0xe4d5a1,180);
 }
 ui_label("ZUMA",187,90,3,0xf5d77e);
 if(q2l_on()){
  dlabel(missing?"NO ZUMA IPG":"WRONG OR DAMAGED GAME FILE",187,113,256,2,0xf5d77e);
  dlabel("COPY YOUR ORIGINAL GAME",187,138,256,1,0xe9dfba);
  dlabel("Zuma 1.0.ipg",187,155,256,1,0xf5d77e);
  dlabel("ON YOUR SD CARD",187,178,256,1,0xe9dfba);
  dlabel(".zuma",187,195,256,1,0xf5d77e);
  if(!missing)dlabel("SEE zuma.log FOR DETAILS",187,216,256,1,0xe9dfba);
 }else{
 ui_label(missing?"NO ZUMA IPG":"INVALID ZUMA IPG",187,120,2,0xf5d77e);
 ui_label(missing?"COPY YOUR ORIGINAL GAME":"WRONG OR DAMAGED GAME FILE",187,148,1,0xe9dfba);
 ui_label("Zuma 1.0.ipg",187,165,2,0xf5d77e);
 ui_label("INTO THE .zuma FOLDER",187,187,2,0xe9dfba);
 ui_label("ON YOUR SD CARD",187,205,1,0xe9dfba);
 if(!missing)ui_label("SEE zuma.log FOR DETAILS",187,220,1,0xe9dfba);
 }
 rect(146,238,83,24,0x78623d,256);
 rect(149,241,77,18,0x673b79,256);
 rect_frame(149,241,77,18,0xd3b9d8,256);
 if(!say(fb,VIEW_W,VIEW_H,"CLOSE",187,244,15,72,0xffffff,0x100b07))ui_label("CLOSE",187,244,2,0xffffff);
 present(fb);
 present(fb);
 wait_key();
}
int game_main(void){
 FILE *config=fopen("/mnt/data/config.ini","r");
 int percent=wheel_config(config);
 if(config)fclose(config);
 menu_wheel_threshold=wheel_threshold(percent);
 aim_wheel_percent=percent;
 logf_("Menu and aim wheel sensitivity: %d%%",percent);
 Zip *z=zip_open("Zuma 1.0.ipg");
 if(!z){ipg_error(access("Zuma 1.0.ipg",F_OK)!=0);return 1;}
 unsigned splash_size=0;
 uint8_t *splash=zip_read(z,"Zuma.raw.lcd5",&splash_size);
 int splash_ok=splash_draw(splash,splash_size,fb,VIEW_W,VIEW_H);
 free(splash);
 uint64_t splash_start=now_us();
 if(splash_ok)present(fb);
 else logf_("Original launch image unavailable");
 if(!load_catalog(z)){ipg_error(0);zip_close(z);return 1;}
 load_marbles(z);
 if(!marble_ready||!frog_ready||!skull_ready){ipg_error(0);zip_close(z);return 1;}
 if(!load_hud(z)){ipg_error(0);zip_close(z);return 1;}
 render_cache_init();load_special(z);
 settings_load();load_effects(z);
 if(!menu_load(z)){ipg_error(0);release_effects();zip_close(z);return 1;}
 /* The recording shows roughly two seconds of the static launch image.
  * Load the actual resources during this interval, not a fabricated animation. */
 while(splash_ok&&!quit_asked()&&now_us()-splash_start<2000000u){
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){}
  sleep_us(20000);
 }
 if(quit_asked()){release_effects();zip_close(z);return 0;}
 Progress progress=progress_load();
 unlock_load(progress.level);
 title_again:;
 input_game(0);
 if(quit_asked()){release_effects();zip_close(z);return 0;}
 music_start(0);
 progress=progress_load();
 int mode=title_screen(z,&progress);
 if(!mode){release_effects();zip_close(z);return 0;}
 unsigned score=progress.score,shown_temple=0;
 for(int level=(int)progress.level;(unsigned)level<LEVEL_COUNT&&!quit_asked();level++){
  unsigned start_score=score;
  int retry=0,finished=0,exit_save=0;
  progress.level=(unsigned)level;progress.score=score;
  uint64_t load_start=now_us();
  if(!load(z,level)){message("ZUMA","Unsupported level resources. See zuma.log.");wait_key();release_effects();zip_close(z);return 1;}
  logf_("Stage load: %u us",(unsigned)(now_us()-load_start));
  /* Long original m2 track is the provisional gameplay default. */
  music_start(1);
  stage_colors=stages[level].colors;
  struct Chain chains[2]={0};
  int initial=(int)stages[level].initial;
  /* aSET field 3 is a candidate score goal, not yet verified on an iPod. */
  unsigned goal=stages[level].goal;
  int zuma=0;
  logf_("Stage %u: provisional Zuma score goal %u",stages[level].id,goal);
  for(int t=0;t<tracks;t++){
   chains[t].count=initial;chains[t].head=initial*20;
   for(int i=0;i<initial;i++){unsigned color=random_color();if(i>=2&&color==chains[t].balls[i-1]&&color==chains[t].balls[i-2])color=(color+1)%stage_colors;chains[t].balls[i]=(unsigned char)color;chains[t].dist[i]=chains[t].head-i*20;}
  }
  float slow=0,reverse=0,accuracy=0;
  unsigned clear_distance=0,destroyed_points=0;
  unsigned streak=0;int gap_shot=0;float jewel_wait=12,jewel_life=0;P jewel={0,0};
  memset(bursts,0,sizeof bursts);memset(blasts,0,sizeof blasts);memset(pops,0,sizeof pops);
  float fire_age=1.0f,stage_age=0;
  int loaded=(int)random_color(),next=(int)random_color(),shot=0,sc=0,paused=0;
  float angle=0;P projectile={0,0},vel={0,0};
  int resumed=0;
  if(mode==1){
   Resume saved=loaded_snapshot;
   if(snapshot_present&&resume_valid(&saved,(unsigned)level,start_score,progress.lives)){
    score=saved.score;seed=saved.random_seed;clear_distance=saved.clear_distance;destroyed_points=saved.destroyed_points;streak=saved.streak;
    zuma=saved.zuma;gap_shot=saved.gap_shot;loaded=saved.loaded;next=saved.next;shot=saved.shot;sc=saved.sc;
    slow=saved.slow;reverse=saved.reverse;accuracy=saved.accuracy;jewel_wait=saved.jewel_wait;jewel_life=saved.jewel_life;
    fire_age=saved.fire_age;stage_age=saved.stage_age;angle=saved.angle;jewel=saved.jewel;projectile=saved.projectile;vel=saved.vel;
    memcpy(chains,saved.chains,sizeof chains);resumed=1;logf_("Resumed saved stage %u",stages[level].id);
   }else{
    if(snapshot_present)logf_("Resume invalid; restarting from stage checkpoint");
    progress_save(progress);
   }
   snapshot_present=0;
  }
  unsigned temple=stages[level].id/10;
  if(mode==1&&!resumed&&temple!=shown_temple&&!quit_asked()){
   if(!temple_intro(temple)){music_stop();goto title_again;}
  }
  shown_temple=temple;
  if(!resumed&&!quit_asked())stage_intro((unsigned)level,score,progress.lives,goal);
  if(!quit_asked()){ambience_start();if(!resumed)effect(SFX_LAND);}
  uint64_t last=now_us();
  unsigned frames=0,late_frames=0,max_frame=0,sim_total=0,draw_total=0,present_total=0,work_total=0;
  rotation_hits=rotation_misses=0;
  uint64_t stats_start=last;
  input_game(1);
  while(!quit_asked()){
   uint64_t frame_start=now_us();
   music_poll();
   int k,a,b,c;
   while(next_event(&k,&a,&b,&c)){
    if(k=='w'&&a>=-100&&a<=100)angle-=a*TAU/200*(aim_wheel_percent/50.0f);
    if(k=='a')angle=fatan2((float)c,(float)b);
    if(k=='k'&&a){
     if(b==K_RETURN){paused=1;}
     if(paused)break;
     if(b==K_PLAY){paused=1;break;}
     if(b==K_PREV||b==K_NEXT){int t=loaded;loaded=next;next=t;effect(SWAP);}
     if(b==K_CENTRE){if(paused)paused=0;else if(!shot){shot=1;gap_shot=0;fire_age=0;projectile=frog_muzzle(frog,fcos(angle),fsin(angle));float shot_speed=zuma_shot_speed(accuracy>0);vel=(P){fcos(angle)*shot_speed,fsin(angle)*shot_speed};sc=loaded;loaded=next;next=ammo_color(zuma?remaining_colors(chains,tracks):0);effect(FIRE);}}
    }
    if(k=='t'&&a=='d')angle=fatan2(c-frog.y,b-frog.x);
   }
   if(paused){
    input_game(0);
    ambience_stop();
    static const char *const pause_rows[]={"CONTINUE GAME","VOLUME","OPTIONS","ABANDON GAME","EXIT & SAVE"};
    for(;;){
     int pick=choice("PAUSE",pause_rows,5);
     if(quit_asked()||pick==4){exit_save=1;break;}
     if(pick==1){volume_options();continue;}
     if(pick==2){audio_options();continue;}
     if(pick==3){
      static const char *const confirm[]={"KEEP PLAYING","ABANDON GAME"};
      if(choice("ABANDON GAME?",confirm,2)!=1)continue;
      music_stop();if(mode==1){if(score>progress.best)progress.best=score;progress.level=0;progress.score=0;progress.lives=3;progress.life_milestone=0;progress_save(progress);}goto title_again;
     }
     break;
    }
    if(exit_save)break;
    input_game(1);
    paused=0;music_apply();ambience_start();last=now_us();
   }
   angle=wrap_pi(angle);
   uint64_t now=now_us();
   uint64_t elapsed=now>=last?now-last:0;
   unsigned us=elapsed>50000u?50000u:(unsigned)elapsed;
   float dt=(float)us/1000000.0f;
   last=now;
   if(!paused){
    update_bursts(dt);score_update(dt);
    fire_age=clampf(fire_age+dt,0,1);stage_age=clampf(stage_age+dt,0,1);
    slow=clampf(slow-dt,0,SLOW_SECONDS);reverse=clampf(reverse-dt,0,REVERSE_SECONDS);accuracy=clampf(accuracy-dt,0,ACCURACY_SECONDS);
    P previous=projectile;
    if(shot){
     projectile.x+=vel.x*dt;projectile.y+=vel.y*dt;

    }
    jewel_wait-=dt;if(jewel_life>0){jewel_life-=dt;if(jewel_life<=0){spawn_sparkle(jewel);effect(SFX_VANISH);}}
    if(jewel_wait<=0){jewel_wait=18;if(!zuma&&bonus_site_count&&zuma_coin_points(stages[level].id/10)){random_color();jewel=bonus_sites[seed%bonus_site_count];jewel_life=6;effect(SFX_JEWEL);}}
    
    int lost=0,done=1,hit_track=-1,hit_index=-1;
    float hit_time=2,gap_time=2,hit_dist=0;
    for(active_track=0;active_track<tracks;active_track++){
    struct Chain *chain=&chains[active_track];
    unsigned char *balls=chain->balls,*power=chain->power;
    int count=chain->count;
    float head=chain->head;
    if(!count&&zuma)continue;
    if(!zuma)clear_distance=0;
    float speed=20+stages[level].speed;
    float movement=dt*(reverse>0?-32:slow>0?10:speed);
    float *dist=chain->dist;
    int old_count=count;
    float old_dist[MAX_BALL];
    if(shot)for(int i=0;i<count;i++)old_dist[i]=dist[i]+chain->offset[i];
    chain->insert_delay=clampf(chain->insert_delay-dt,0,1);
    for(int i=0;i<count;i++){if(power[i]){chain->power_life[i]-=dt;if(chain->power_life[i]<=0)power[i]=NORMAL;}dist[i]+=movement;float step=dt*180;chain->offset[i]=clampf(chain->offset[i],-100,100);if(chain->offset[i]>0)chain->offset[i]=clampf(chain->offset[i]-step,0,100);else chain->offset[i]=clampf(chain->offset[i]+step,-100,0);}
    /* Matching ends pull the leading contiguous segment backward.
     * Nonmatching gaps close through forward travel of the rear segment. */
    chain_close_gaps(dist,balls,count,dt);
    if(count)head=dist[0];
    if(!zuma&&reverse<=0&&count<MAX_BALL-1&&(!count||dist[count-1]>=20)){
     dist[count]=count?dist[count-1]-20:20;chain->offset[count]=0;
     unsigned color=random_color();if(count>=2&&color==balls[count-1]&&color==balls[count-2])color=(color+1)%stage_colors;
     balls[count]=(unsigned char)color;
     chain->spawned++;
     int has_power=0;for(int j=0;j<count;j++)if(power[j])has_power=1;
     power[count]=(unsigned char)(power_ready&&!has_power&&chain->spawned%POWER_INTERVAL==0?1+(seed%4):0);
     chain->power_life[count]=POWER_LIFETIME;
     count++;head=dist[0];
    }
    chain->count=count;chain->head=head;
    if(count&&head>=pn[active_track]){lost=1;break;}
    if(shot){
     float vx=projectile.x-previous.x,vy=projectile.y-previous.y;
     for(int i=1;i<count;i++){
      float front=dist[i-1]+chain->offset[i-1],back=dist[i]+chain->offset[i];
      float middle=(front+back)*0.5f;
      if(front-back<=45||back<0||covered(front)||covered(back)||covered(middle))continue;
      P mid=pos(middle);
      float contact=chain_hit_time(previous.x-mid.x,previous.y-mid.y,vx,vy,8);
      if(contact>=0&&contact<gap_time)gap_time=contact;
     }
     for(int i=0;i<count;i++){
      float visible=dist[i]+chain->offset[i];
      float from=i<old_count?old_dist[i]:visible;
      /* New spawns exist only at the end of this simulation step. */
      float along=chain_track_hit_fast(path[active_track],hidden[active_track],pn[active_track],
       path_bounds[active_track],from,visible,i<old_count?previous:projectile,projectile,20);
      if(i>=old_count&&along>=0)along=1;
      if(along>=0&&along<hit_time){
       hit_time=along;hit_track=active_track;hit_index=i;
       hit_dist=from+(visible-from)*along;
      }
     }
    }
    }
    if(!lost&&shot&&zuma_gap_before_hit(gap_time,hit_time))gap_shot=1;
    /* Collect only along the unobstructed portion of the shot. */
    if(!lost&&shot&&jewel_life>0){
     float vx=projectile.x-previous.x,vy=projectile.y-previous.y;
     float contact=chain_hit_time(previous.x-jewel.x,previous.y-jewel.y,vx,vy,15);
     if(contact>=0&&contact<=hit_time){jewel_life=0;spawn_sparkle(jewel);unsigned coin=zuma_coin_points(stages[level].id/10);score+=coin;destroyed_points+=coin;score_pop(jewel,coin);effect(SFX_COIN);}
    }
    unsigned frame_clear_distance=0;
    unsigned char remove_ball[2][MAX_BALL]={0};
    int match_center[2]={-1,-1};
    unsigned match_combo[2]={1,1};
    if(!lost)for(active_track=0;active_track<tracks;active_track++){
    struct Chain *chain=&chains[active_track];
    unsigned char *balls=chain->balls,*power=chain->power;
    float *dist=chain->dist;
    int count=chain->count;
    int lo=0,hi=-1;
    unsigned combo=chain->combo?chain->combo:1;
    if(shot&&active_track==hit_track&&count<MAX_BALL){
     int i=hit_index;
     projectile.x=previous.x+(projectile.x-previous.x)*hit_time;
     projectile.y=previous.y+(projectile.y-previous.y)*hit_time;
     shot=0;
     /* Use the same animated track coordinate as swept collision detection. */
     float impact_dist=hit_dist;
     P ahead=pos(impact_dist+10),behind=pos(impact_dist-10);
     float ax=ahead.x-projectile.x,ay=ahead.y-projectile.y,bx=behind.x-projectile.x,by=behind.y-projectile.y;
     if(ax*ax+ay*ay>bx*bx+by*by)i++;
     float at=i<count?dist[i]+20:dist[i-1]-20;
     if(i>0&&i<count&&dist[i-1]-dist[i]>=40)at=dist[i-1]-20;
     memmove(balls+i+1,balls+i,(unsigned)(count-i));
     memmove(power+i+1,power+i,(unsigned)(count-i));
     memmove(chain->power_life+i+1,chain->power_life+i,(unsigned)(count-i)*sizeof(float));
     memmove(dist+i+1,dist+i,(unsigned)(count-i)*sizeof *dist);
     memmove(chain->offset+i+1,chain->offset+i,(unsigned)(count-i)*sizeof(float));
     balls[i]=(unsigned char)sc;power[i]=NORMAL;chain->power_life[i]=0;dist[i]=at;chain->offset[i]=0;count++;effect(CLICK);
     chain->insert_delay=0.12f;chain->pending_gap=0;
     for(int j=i-1;j>=0;j--)if(dist[j]<dist[j+1]+20){float old=dist[j];dist[j]=dist[j+1]+20;chain->offset[j]+=old-dist[j];}
     combo=1;chain->combo=1;
     if(chain_run(dist,balls,count,i,&lo,&hi)>=3){
      /* Resolve the direct match now. Its gap and streak belong to this shot,
       * not to whichever unrelated run is found after the insertion delay. */
      chain->insert_delay=0;chain->pending_gap=gap_shot;
      if(streak<10)streak++;
      chain->streak_bonus=zuma_streak_bonus(streak);
     }else{streak=0;chain->streak_bonus=0;}
    }
    /* Reactions wait for logical and animated neighbors to reconnect.
     * Direct shot matches above remain immediate; a shot in flight does not
     * reset an existing cascade, including one on the other track. */
    if(hi-lo<2)chain_reconnect_match(dist,chain->offset,balls,count,&lo,&hi);
    if(hi-lo>=2&&chain->insert_delay<=0){
     match_center[active_track]=(lo+hi)/2;
     match_combo[active_track]=combo;
     for(int j=lo;j<=hi;j++)remove_ball[active_track][j]=1;
    }else{
     if(!chain_has_gap(dist,chain->offset,count)){chain->combo=1;if(chain->insert_delay<=0)chain->pending_gap=0;}
    }
    chain->count=count;chain->head=count?dist[0]:0;
    }
    if(!lost){
     /* The original manual describes a radius, not adjacent array indices.
      * Snapshot actual displayed positions after insertion on both tracks.
      * A 44 px radius is provisional, until original footage can be measured. */
     ChainPoint points[2][MAX_BALL];
     unsigned char visible[2][MAX_BALL]={0},detonated[2][MAX_BALL]={0};
     int has_match=0;
     for(int t=0;t<tracks;t++)if(match_center[t]>=0)has_match=1;
     if(has_match){
      for(active_track=0;active_track<tracks;active_track++){
       struct Chain *chain=&chains[active_track];
       for(int j=0;j<chain->count;j++){
        float d=chain->dist[j]+chain->offset[j];P p=pos(d);
        points[active_track][j]=(ChainPoint){p.x,p.y};
        visible[active_track][j]=(unsigned char)(d>=0&&!covered(d));
       }
      }
      int again;
      do{
       again=0;
       for(int t=0;t<tracks;t++)for(int j=0;j<chains[t].count;j++){
        if(!remove_ball[t][j]||detonated[t][j]||chains[t].power[j]!=BOMB)continue;
        detonated[t][j]=1;effect(SFX_BOMB);again=1;
        if(visible[t][j])spawn_blast(points[t][j]);
        for(int u=0;u<tracks;u++)chain_mark_blast(points[u],visible[u],remove_ball[u],chains[u].count,points[t][j],44.0f);
       }
      }while(again);
     }
     for(active_track=0;active_track<tracks;active_track++){
      struct Chain *chain=&chains[active_track];
      int count=chain->count,n=0,first=-1;
      for(int j=0;j<count;j++)if(remove_ball[active_track][j]){
       if(first<0)first=j;
       n++;
       if(chain->power[j]==SLOW){slow=SLOW_SECONDS;effect(SFX_SLOW);}
       if(chain->power[j]==REVERSE){reverse=REVERSE_SECONDS;effect(SFX_REVERSE);}
       if(chain->power[j]==ACCURACY){accuracy=ACCURACY_SECONDS;effect(SFX_ACCURACY);}
       spawn_burst(pos(chain->dist[j]+chain->offset[j]));
      }
      if(n){
       effect(MATCH);
       int direct=match_center[active_track]>=0;
       unsigned combo=direct?match_combo[active_track]:1;
       if(combo>1)effect(SFX_CHAIN);
       if(direct&&chain->streak_bonus){
        unsigned tier=streak>5?streak-5:0;if(tier>4)tier=4;
        effect(SFX_CHIME1+(int)tier);
       }
       unsigned points_earned=zuma_match_points((unsigned)n,combo,direct&&chain->pending_gap)+(direct?chain->streak_bonus:0);
       destroyed_points+=points_earned;
       if(direct&&chain->pending_gap)effect(SFX_GAP);
       chain->streak_bonus=0;chain->pending_gap=0;
       int center=direct?match_center[active_track]:first;
       score_pop(pos(chain->dist[center]+chain->offset[center]),points_earned);score+=points_earned;
       if(count==n){int left=clampi(pn[active_track]-(int)chain->dist[0],0,MAX_PATH);frame_clear_distance+=(unsigned)left;}
       /* A circular blast can hit disjoint segments, so compact each array
        * together and leave the intervening distances for gap closure. */
       int write=0;
       for(int j=0;j<count;j++)if(!remove_ball[active_track][j]){
        chain->balls[write]=chain->balls[j];chain->power[write]=chain->power[j];
        chain->power_life[write]=chain->power_life[j];
        chain->dist[write]=chain->dist[j];chain->offset[write]=chain->offset[j];write++;
       }
       chain->count=write;chain->head=write?chain->dist[0]:0;
       chain->combo=combo+1;
      }
      if(chain->count)done=0;
     }
    }
    if(shot&&(hit_track>=0||projectile.x<ORIGINAL_X||projectile.x>=ORIGINAL_X+ORIGINAL_W||projectile.y<ORIGINAL_Y||projectile.y>=ORIGINAL_Y+ORIGINAL_H)){shot=0;streak=0;}
    if(mode==1){unsigned lives=zuma_award_lives(score,&progress.life_milestone,progress.lives);if(lives>progress.lives){progress.lives=lives;effect(SFX_EXTRA_LIFE);}}
    if(!zuma&&zuma_goal_met(destroyed_points,goal)){zuma=1;effect(CLEAR);logf_("Zuma goal reached: %u/%u",destroyed_points,goal);}
    if(zuma&&!lost)clear_distance+=frame_clear_distance;
    if(zuma&&!lost&&!done)refresh_ammo(remaining_colors(chains,tracks),&loaded,&next);
    if(lost){
     input_game(0);
     finished=1;music_stop();ambience_stop();effect(WARNING);
     unsigned remaining=progress.lives>0?progress.lives-1:0;
     if(mode==2){
      challenge_record((unsigned)level,score);
      stage_loss_screen(chains,(unsigned)level,score,0,destroyed_points,goal);
      if(!quit_asked())gameover_screen(score,challenge_best[level]);
      goto title_again;
     }
     if(score>progress.best)progress.best=score;
     progress.lives=remaining;
     if(!remaining){
      progress.level=0;progress.score=0;progress.lives=3;progress.life_milestone=0;progress_save(progress);
      stage_loss_screen(chains,(unsigned)level,score,0,destroyed_points,goal);
      if(!quit_asked())gameover_screen(score,progress.best);
      goto title_again;
     }
     progress.score=start_score;progress_save(progress);
     stage_loss_screen(chains,(unsigned)level,score,remaining,destroyed_points,goal);
     score=start_score;retry=1;break;
    }
    if(zuma&&done){input_game(0);finished=1;unsigned bonus=zuma_clear_bonus(clear_distance);score+=bonus;if(mode==1){unsigned lives=zuma_award_lives(score,&progress.life_milestone,progress.lives);if(lives>progress.lives){progress.lives=lives;effect(SFX_EXTRA_LIFE);}}logf_("Provisional clear bonus: %u",bonus);music_stop();ambience_stop();effect(CLEAR);if(mode==2){challenge_record((unsigned)level,score);stage_complete_screen(score);goto title_again;}unsigned following=zuma_next_stage((unsigned)level,LEVEL_COUNT);
     int victory=following==LEVEL_COUNT;
     if(!victory)unlock_stage(following);
     if(score>progress.best)progress.best=score;
     progress.level=victory?0:following;
     progress.score=victory?0:score;
     if(victory){progress.lives=3;progress.life_milestone=0;}
     progress_save(progress);
     logf_("Stage %u cleared; score %u",stages[level].id,score);
     stage_complete_screen(score);
     if(victory){if(!quit_asked())victory_screen(score);goto title_again;}
     break;}
   }
   uint64_t draw_start=now_us();
   memcpy(fb,bg,sizeof bg);
   for(active_track=0;active_track<tracks;active_track++){
    struct Chain *chain=&chains[active_track];
    roll_frame=0;
    P end=pos(pn[active_track]-1);
    float danger=chain->count?clampf(1-(pn[active_track]-chain->head)/180.0f,0,1):0;
    unsigned sf=(unsigned)(danger*(skull_frames-1)+0.5f);
    if(skull_ring_ready)rotated_art(skull_ring,44,(int)end.x,(int)end.y,0);
    rotated_art(skull_art[sf],44,(int)end.x,(int)end.y,0);
    for(int i=chain->count-1;i>=0;i--){float distance=chain->dist[i]+chain->offset[i];if(distance<0||covered(distance))continue;P p=pos(distance);roll_frame=(unsigned)(distance/2);marble_shadow((int)p.x,(int)p.y);if(power_ready&&chain->power[i])rgba_blit(scaled_power[chain->balls[i]][chain->power[i]-1],20,20,(int)p.x-10,(int)p.y-10);else marble((int)p.x,(int)p.y,chain->balls[i]);}
   }
   int fx=(int)frog.x,fy=(int)frog.y;
   P direction={fcos(angle),fsin(angle)};
   P mouth=frog_muzzle(frog,direction.x,direction.y);
   P reserve=frog_muzzle(frog,-direction.x,-direction.y);
   /* A short blink is independent of the firing sequence. Use the actual
    * tongue and lip patches for launch/recovery, not the eye frames. */
   unsigned ff=frog_pose(fire_age,(unsigned)(frame_start%4200000u),frog_frames);
   if(accuracy>0)draw_guide(chains,mouth,direction,loaded);
   rotated_art(frog_art[ff],52,fx,fy,angle-PI/2);
   roll_frame=0;
   if(frog_mouth_loaded(fire_age))marble((int)mouth.x,(int)mouth.y,loaded);
   marble((int)reserve.x,(int)reserve.y,next);
   if(jewel_life>0){
    unsigned frame=(unsigned)((6-jewel_life)*12)%COIN_FRAMES;
    int x=(int)jewel.x,y=(int)jewel.y;
    marble_shadow(x,y);
    rgba_blit(coin_art[frame],COIN_SIDE,COIN_SIDE,x-COIN_SIDE/2,y-COIN_SIDE/2);
    if(sparkle_ready){unsigned spark=(unsigned)((6-jewel_life)*12)%6;rgba_blit(sparkle_art[spark],10,10,x-10,y-10);}
   }
   draw_bursts();draw_blasts();score_draw();
   if(shot)marble((int)projectile.x,(int)projectile.y,sc);
   hud(score,(unsigned)level,progress.lives,destroyed_points,goal);
   if(stage_age<0.45f)darken((int)(220*(1-stage_age/0.45f)));
   if(paused)darken(120);
   uint64_t present_start=now_us();
   present(fb);
   uint64_t frame_end=now_us();
   unsigned work=render_elapsed(frame_start,frame_end);
   sim_total+=render_elapsed(frame_start,draw_start);draw_total+=render_elapsed(draw_start,present_start);present_total+=render_elapsed(present_start,frame_end);work_total+=work;
   if(work>max_frame)max_frame=work;
   if(work>25000u)late_frames++;
   frames++;
   if(frame_end-stats_start>=5000000u){
    logf_("Perf: %u frames; %u late; max %u us; avg sim/input %u draw %u present %u work %u us; rotation hit/miss %u/%u",frames,late_frames,max_frame,sim_total/frames,draw_total/frames,present_total/frames,work_total/frames,rotation_hits,rotation_misses);
    frames=late_frames=max_frame=sim_total=draw_total=present_total=work_total=0;rotation_hits=rotation_misses=0;stats_start=frame_end;
   }
   if(work<25000u)sleep_us(25000u-work);
  }
  input_game(0);
  if(exit_save||quit_asked()){
   if(!finished&&mode==1){
    Resume saved={0};
    saved.level=(unsigned)level;saved.start_score=start_score;saved.lives=progress.lives;saved.score=score;saved.random_seed=seed;
    saved.clear_distance=clear_distance;saved.destroyed_points=destroyed_points;saved.streak=streak;saved.tracks=tracks;
    saved.zuma=zuma;saved.gap_shot=gap_shot;saved.loaded=loaded;saved.next=next;saved.shot=shot;saved.sc=sc;
    saved.slow=slow;saved.reverse=reverse;saved.accuracy=accuracy;saved.jewel_wait=jewel_wait;saved.jewel_life=jewel_life;
    saved.fire_age=fire_age;saved.stage_age=stage_age;saved.angle=wrap_pi(angle);saved.jewel=jewel;saved.projectile=projectile;saved.vel=vel;
    memcpy(saved.chains,chains,sizeof chains);
    if(score>progress.best)progress.best=score;
    if(resume_valid(&saved,(unsigned)level,start_score,progress.lives)){
     if(progress_commit(progress,&saved))logf_("Saved stage %u",stages[level].id);
     else logf_("Unable to save in-stage state; previous save retained");
    }else{
     logf_("Invalid live state; saving stage checkpoint instead");
     progress_save(progress);
    }
   }
   release_effects();zip_close(z);return 0;
  }
  if(retry)level--;
 }
 if(!quit_asked())goto title_again;
 release_effects();zip_close(z);return 0;
}
