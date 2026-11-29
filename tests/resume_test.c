#include "resume.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
int main(void){
 const char *path="/tmp/q2-zuma-resume-test.bin",*temp="/tmp/q2-zuma-resume-test.tmp";
 unsigned in[]={5,17,42,0},out[4]={0};
 unlink(path);unlink(temp);
 assert(!resume_read(path,out,sizeof out));
 assert(resume_write(path,temp,in,sizeof in));
 assert(resume_read(path,out,sizeof out)&&!memcmp(in,out,sizeof in));
 assert(!resume_read(path,out,sizeof out-1));
 FILE *f=fopen(path,"r+b");assert(f);
 assert(fseek(f,16,SEEK_SET)==0);assert(fputc(99,f)==99);fclose(f);
 assert(!resume_read(path,out,sizeof out));
 assert(resume_write(path,temp,in,sizeof in));
 f=fopen(path,"ab");assert(f);fputc(1,f);fclose(f);
 assert(!resume_read(path,out,sizeof out));
 assert(record_write(path,temp,in,sizeof in));
 int checked=0;
 assert(record_read(path,out,sizeof out,&checked)==sizeof out&&checked&&!memcmp(in,out,sizeof in));
 assert(!record_write(path,"/nonexistent-q2-zuma-dir/file",in,sizeof in));
 assert(record_read(path,out,sizeof out,&checked)==sizeof out&&checked);
 f=fopen(path,"r+b");assert(f);assert(fputc(99,f)==99);fclose(f);
 assert(!record_read(path,out,sizeof out,&checked));
 f=fopen(path,"wb");assert(f);assert(fwrite(in,sizeof in,1,f)==1);assert(!fclose(f));
 assert(record_read(path,out,sizeof out,&checked)==sizeof out&&!checked);
 unlink(path);unlink(temp);
 return 0;
}
