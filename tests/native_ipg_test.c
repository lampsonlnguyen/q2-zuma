/* Native integration probe, compiled by regular CI and run with the user's
 * own IPG via make check-ipg. No original resources are stored in the repo. */
#include "../src/game.c"
#include <assert.h>
#include <stdarg.h>

void logf_(const char *fmt,...){
 va_list args;
 va_start(args,fmt);
 vfprintf(stdout,fmt,args);
 va_end(args);
 putchar('\n');
}
static unsigned frame_hash(void){
 unsigned h=2166136261u;
 for(unsigned i=0;i<VIEW_W*VIEW_H;i++){h^=fb[i]&0xffffffu;h*=16777619u;}
 return h;
}
int main(int argc,char **argv){
 if(argc==1){
  struct Chain probe[2]={0};
  stage_colors=6;
  probe[0].count=2;probe[0].balls[0]=1;probe[0].balls[1]=2;
  probe[1].count=1;probe[1].balls[0]=4;
  unsigned mask=remaining_colors(probe,2);
  assert(mask==22);
  int loaded=5,next=0;
  refresh_ammo(mask,&loaded,&next);
  assert(mask&(1u<<loaded));assert(mask&(1u<<next));
  int old=loaded;
  refresh_ammo(mask,&loaded,&next);assert(loaded==old);
  puts("Native ammo integration passed");
  return 0;
 }
 assert(argc==2);
 Zip *z=zip_open(argv[1]);assert(z);
 clip_reset();
 assert(load_catalog(z)&&LEVEL_COUNT==76);
 load_marbles(z);assert(marble_ready&&frog_ready&&skull_ready&&skull_ring_ready);
 assert(frog_frames==FROG_POSES&&aim_ready);
 /* Confirm direct decoding/scaling uses exactly the original sampling. */
 unsigned msize=0,mw,mh;Resource mb;
 uint8_t *mp=zip_read(z,"zuma_game.ro",&msize);assert(mp&&ro_get(mp,msize,"aBST",9,&mb));
 uint32_t raw[17*17],scaled[20*20];
 assert(ro_sprite(mb,100,raw,17*17,&mw,&mh)&&mw==17&&mh==17);
 render_scale(scaled,20,20,raw,17,17);assert(!memcmp(scaled,scaled_marbles[0][0],sizeof scaled));free(mp);
 assert(load_hud(z)&&menu_load(z));
 load_special(z);assert(power_ready&&burst_ready&&shadow_ready&&sparkle_ready&&temple_ready&&blast_ready);
 load_effects(z);
 for(int i=0;i<EFFECT_COUNT;i++){
  assert(effects[i].data&&effects[i].len&&effects[i].rate>=8000);
  free((void *)effects[i].data);effects[i]=(Sound){0};
 }
 render_cache_init();
 unsigned size=0;uint8_t *splash=zip_read(z,"Zuma.raw.lcd5",&size);
 assert(splash_draw(splash,size,fb,VIEW_W,VIEW_H));
 free(splash);
 unsigned splash_hash=frame_hash();
 menu_background(title_bg);
 for(int i=0;i<6;i++)menu_button((unsigned)i,i,i==0,1);
 unsigned title_hash=frame_hash();assert(title_hash!=splash_hash);
 dialog_panel();
 dlabel("EXIT & SAVE",187,112,236,2,0xffdd58);
 dialog_button(2,187,236,1);
 assert(frame_hash()!=title_hash);
 temple_backdrop=malloc(RECON_W*RECON_H*sizeof *temple_backdrop);assert(temple_backdrop);
 recon_temple(temple_backdrop);recon_first_shrine(temple_backdrop);
 temple_draw(1,0);unsigned temple_hash=frame_hash();temple_draw(1,1);
 assert(frame_hash()!=temple_hash);
 recon_temple(temple_backdrop);temple_draw(10,0);temple_hash=frame_hash();temple_draw(10,1);
 assert(frame_hash()!=temple_hash);free(temple_backdrop);temple_backdrop=0;
 memset(fb,0,VIEW_W*VIEW_H*sizeof *fb);
 unsigned empty_hash=frame_hash();spawn_blast((P){187,160});draw_blasts();
 assert(frame_hash()!=empty_hash);update_bursts(0.5f);
 memset(fb,0,VIEW_W*VIEW_H*sizeof *fb);draw_blasts();assert(frame_hash()==empty_hash);
 unsigned dual=0,temples=0,previous_temple=0;
 for(unsigned i=0;i<LEVEL_COUNT;i++){
  unsigned temple=stages[i].id/10;
  if(temple!=previous_temple){assert(temple==previous_temple+1);temples++;previous_temple=temple;}
  assert(load(z,(int)i));
  unsigned cached=stages[i].map;
  assert(cached_map==(int)cached);
  active_track=tracks-1;
  assert(load(z,(int)i)&&active_track==0&&cached_map==(int)cached);
  assert(tracks==1||tracks==2);
  dual+=(tracks==2);
  for(int t=0;t<tracks;t++){
   assert(pn[t]>=300&&pn[t]<=MAX_PATH);
   for(int j=1;j<pn[t];j++){
    float dx=path[t][j].x-path[t][j-1].x,dy=path[t][j].y-path[t][j-1].y;
    assert(dx*dx+dy*dy<16);
    const ChainBounds *box=&path_bounds[t][j/CHAIN_BOUND_BLOCK];
    assert(path[t][j].x>=box->minx&&path[t][j].x<=box->maxx&&path[t][j].y>=box->miny&&path[t][j].y<=box->maxy);
    active_track=t;
    P half=pos(j-0.5f);
    assert(fabs_(half.x-(path[t][j].x+path[t][j-1].x)*0.5f)<0.001f);
    assert(fabs_(half.y-(path[t][j].y+path[t][j-1].y)*0.5f)<0.001f);
   }
  }
  memcpy(fb,bg,sizeof bg);
  unsigned bare=frame_hash();
  stage_colors=stages[i].colors;
  for(active_track=0;active_track<tracks;active_track++){
   P end=pos(pn[active_track]-1);
   rotated_art(skull_ring,44,(int)end.x,(int)end.y,0);
   rotated_art(skull_art[0],44,(int)end.x,(int)end.y,0);
   for(int j=0;j<5;j++){
    P ball=pos(20+j*20);
    marble_shadow((int)ball.x,(int)ball.y);
    marble((int)ball.x,(int)ball.y,j%(int)stage_colors);
   }
  }
  rotated_art(frog_art[0],52,(int)frog.x,(int)frog.y,0);
  hud(12345,i,3,0,stages[i].goal);
  assert(frame_hash()!=bare);
 }
 assert(temples==13&&stages[LEVEL_COUNT-1].id==131&&stages[LEVEL_COUNT-1].map==21&&dual==12);
 printf("PASS: %u native stage loads/renders (%u dual-track stages); splash=%08x title=%08x\n",LEVEL_COUNT,dual,splash_hash,title_hash);
 zip_close(z);return 0;
}
