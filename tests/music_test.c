#include "music.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/stat.h>
static int reads;
uint8_t *zip_read(Zip *z,const char *name,unsigned *n){(void)z;(void)name;*n=0;reads++;return 0;}
void logf_(const char *fmt,...){(void)fmt;}
int main(void){
 char dir[]="/tmp/zuma-music-test-XXXXXX";
 assert(mkdtemp(dir)&&!chdir(dir)&&!mkdir("music",0700));
 assert(!music_load(0,"../bad").data&&reads==0);
 FILE *f=fopen("music/m1.pcm","wb");assert(f);
 assert(fwrite("abc",1,3,f)==3&&!fclose(f));
 Sound s=music_load(0,"m1");
 assert(s.data&&s.len==3&&s.rate==22050&&s.data[0]=='a'&&reads==0);
 free((void *)s.data);
 assert(!unlink("music/m1.pcm")&&!rmdir("music")&&!chdir("/")&&!rmdir(dir));
 return 0;
}
