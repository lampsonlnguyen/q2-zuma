#include "music.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Same output format as prepare_music.py and the existing ALSA mixer. */
static Sound read_pcm(const char *path){
 Sound s={0};
 FILE *f=fopen(path,"rb");
 if(!f)return s;
 if(!fseek(f,0,SEEK_END)){
  long n=ftell(f);
  if(n>0&&(unsigned long)n<MUSIC_CAP&&!fseek(f,0,SEEK_SET)){
   uint8_t *p=malloc((unsigned)n);
   if(p){
    if(fread(p,1,(unsigned)n,f)==(unsigned)n)s=(Sound){p,(unsigned)n,22050};
    else free(p);
   }
  }
 }
 fclose(f);
 return s;
}
static int known_track(const char *name){
 return name&&(!strcmp(name,"m1")||!strcmp(name,"m2")||!strcmp(name,"m4")||!strcmp(name,"m5")||!strcmp(name,"m6"));
}
Sound music_load(Zip *z,const char *name){
 Sound s={0};
 if(!known_track(name))return s;
 char member[16],fallback[32];
 snprintf(member,sizeof member,"%s.m4a",name);
 snprintf(fallback,sizeof fallback,"music/%s.pcm",name);
 /* Existing user-prepared files take priority to avoid repeated decoding. */
 s=read_pcm(fallback);
 if(s.data)return s;
 if(access("/usr/bin/ffmpeg",X_OK)){logf_("Music: stock ffmpeg unavailable");return s;}
 char dir[]="/tmp/q2-zuma-music-XXXXXX";
 if(!mkdtemp(dir)){logf_("Music: cannot create private temporary directory");return s;}
 char input[64],output[64],cmd[320];
 snprintf(input,sizeof input,"%s/in.m4a",dir);
 snprintf(output,sizeof output,"%s/out.pcm",dir);
 unsigned n=0;
 uint8_t *data=zip_read(z,member,&n);
 if(data&&n&&n<MUSIC_CAP){
  FILE *f=fopen(input,"wb");
  if(f){
   int ok=fwrite(data,1,n,f)==n;
   if(fclose(f))ok=0;
   free(data);data=0;
   if(ok){
    /* Paths consist only of fixed text and mkdtemp's generated suffix.
     * Decode to a seekable file; no second ALSA client or network input. */
    snprintf(cmd,sizeof cmd,"/usr/bin/ffmpeg -nostdin -v error -threads 1 -y -i '%s' -vn -ac 1 -ar 22050 -f u8 -fs %u '%s'",input,MUSIC_CAP,output);
    if(system(cmd)==0)s=read_pcm(output);
   }
  }
 }
 free(data);
 unlink(input);unlink(output);rmdir(dir);
 logf_("Music: %s %s (%u bytes)",member,s.data?"decoded":"unavailable",s.len);
 return s;
}
