/* Actual game music logic, fake decoder and mixer, no ALSA or IPG. */
#include "../src/game.c"
#include <assert.h>
static int playing,starts,stops,fail_decode,paused_flag,gain;
void logf_(const char *fmt,...){(void)fmt;}
int snd_on(void){return 1;}
int snd_play(const Sound *s,int vol,int pan,int loop){
 (void)pan;assert(s->data&&vol>0&&loop);assert(!playing);
 playing=1;starts++;gain=vol;paused_flag=0;return 3;
}
void snd_stop(int ch){assert(ch==3&&playing);playing=0;stops++;}
void snd_set(int ch,int vol,int pan){(void)pan;assert(ch==3&&playing);gain=vol;}
void snd_pause(int ch,int paused){assert(ch==3&&playing);paused_flag=paused;}
Zip *zip_open(const char *p){(void)p;return (Zip *)1;}
void zip_close(Zip *z){(void)z;}
Sound music_load(Zip *z,const char *name){
 (void)z;(void)name;
 if(fail_decode)return (Sound){0};
 uint8_t *p=malloc(4);assert(p);memset(p,128,4);return (Sound){p,4,22050};
}
static void complete(void){
 assert(music_pending);
 for(int i=0;i<2000;i++){
  pthread_mutex_lock(&music_lock);int ready=music_ready;pthread_mutex_unlock(&music_lock);
  if(ready){music_poll();return;}
  usleep(1000);
 }
 assert(0);
}
int main(void){
 music_start(0);assert(music_pending);music_stop();complete();
 assert(!playing&&starts==0&&music_cached==0);
 music_start(0);assert(playing&&starts==1);
 music_menu_key(K_NEXT);assert(!playing&&music_desired==1);
 music_menu_key(K_PLAY);complete();assert(!playing&&music_paused);
 music_menu_key(K_PLAY);assert(playing&&starts==2);
 music_menu_key(K_PLAY);assert(paused_flag);
 music_select(2);assert(!playing&&music_paused&&!music_pending);
 music_menu_key(K_PLAY);complete();assert(playing&&music_cached==2);
 music_stop();music_start(0);assert(playing&&music_desired==2&&!music_pending);
 music_start(1);assert(!playing&&music_desired==1&&music_pending);
 music_select(3);complete();assert(!playing&&music_pending&&music_requested==3);
 music_source=MUSIC_OFF;music_apply();complete();assert(!playing);
 music_source=MUSIC_AUTO;music_apply();assert(playing&&music_cached==3);
 master_volume=0;music_apply();assert(playing&&gain==0);
 music_stop();music_start(1);assert(!playing&&!music_pending);
 master_volume=100;music_apply();assert(playing);
 fail_decode=1;music_select(4);complete();assert(!playing&&music_failed==4);
 music_apply();assert(!music_pending);
 fail_decode=0;music_select(4);complete();assert(playing);
 music_release();assert(!playing&&!music_pending&&!music.data&&stops==starts);
 return 0;
}
