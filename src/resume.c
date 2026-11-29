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
 if(ok&&(fflush(f)||fsync(fileno(f))))ok=0;
 if(fclose(f))ok=0;
 if(ok&&rename(temporary,path)==0)return 1;
 unlink(temporary);return 0;
}

#define RECORD_MAGIC 0x5a435243u
unsigned record_read(const char *path,void *data,unsigned capacity,int *checked){
 *checked=0;
 FILE *f=fopen(path,"rb");if(!f)return 0;
 long n=-1;unsigned size=0;uint32_t tail[2]={0};
 if(!fseek(f,0,SEEK_END))n=ftell(f);
 if(n>0&&(unsigned long)n<=capacity+sizeof tail){
  if(n>=(long)sizeof tail&&!fseek(f,n-(long)sizeof tail,SEEK_SET)&&
     fread(tail,sizeof tail,1,f)==1&&tail[0]==RECORD_MAGIC){
   unsigned payload=(unsigned)n-sizeof tail;
   if(payload&&payload<=capacity&&!fseek(f,0,SEEK_SET)&&
      fread(data,payload,1,f)==1&&checksum(data,payload)==tail[1]){
    size=payload;*checked=1;
   }
  }else if((unsigned long)n<=capacity&&!fseek(f,0,SEEK_SET)&&
           fread(data,(unsigned)n,1,f)==1)size=(unsigned)n;
 }
 fclose(f);return size;
}
int record_write(const char *path,const char *temporary,const void *data,unsigned size){
 if(!size)return 0;
 uint32_t tail[]={RECORD_MAGIC,checksum(data,size)};
 FILE *f=fopen(temporary,"wb");if(!f)return 0;
 int ok=fwrite(data,size,1,f)==1&&fwrite(tail,sizeof tail,1,f)==1;
 if(ok&&(fflush(f)||fsync(fileno(f))))ok=0;
 if(fclose(f))ok=0;
 if(ok&&!rename(temporary,path))return 1;
 unlink(temporary);return 0;
}
