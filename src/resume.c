#include "resume.h"
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
static uint32_t checksum(const void *data,unsigned size){
 const unsigned char *p=data;uint32_t v=2166136261u;
 while(size--){v^=*p++;v*=16777619u;}
 return v;
}
int resume_read(const char *path,void *data,unsigned size){
 uint32_t header[4];
 FILE *f=fopen(path,"rb");
 if(!f)return 0;
 int ok=fseek(f,0,SEEK_END)==0&&ftell(f)==(long)(sizeof header+size)&&fseek(f,0,SEEK_SET)==0
  &&fread(header,sizeof header,1,f)==1&&header[0]==0x5a52534du&&header[1]==1&&header[2]==size
  &&fread(data,size,1,f)==1&&header[3]==checksum(data,size);
 fclose(f);return ok;
}
int resume_write(const char *path,const char *temporary,const void *data,unsigned size){
 uint32_t header[]={0x5a52534du,1,size,checksum(data,size)};
 FILE *f=fopen(temporary,"wb");
 if(!f)return 0;
 int ok=fwrite(header,sizeof header,1,f)==1&&fwrite(data,size,1,f)==1;
 if(fclose(f))ok=0;
 if(ok&&rename(temporary,path)==0)return 1;
 unlink(temporary);return 0;
}
