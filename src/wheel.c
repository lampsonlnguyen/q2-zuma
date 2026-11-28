#include "wheel.h"
#include <string.h>
/* Match Q2 Pod playback.c: 28 raw units at 50%, in sixteenths. */
int wheel_threshold(int percent){
 if(percent<10||percent>200||percent%10)percent=50;
 return (28*16*50+percent/2)/percent;
}
int wheel_config(FILE *file){
 char line[256];int section=0;
 if(!file)return 50;
 while(fgets(line,sizeof line,file)){
  char *p=line;
  while(*p==' '||*p=='\t')p++;
  char *e=p+strlen(p);
  while(e>p&&(e[-1]=='\n'||e[-1]=='\r'||e[-1]==' '||e[-1]=='\t'))*--e=0;
  if(*p=='['){section=!strcmp(p,"[Q2POD]");continue;}
  if(section&&!strncmp(p,"WHEELSENSITIVITY=",17)){
   p+=17;
   int n=0;
   if(*p<'1'||*p>'9')return 50;
   while(*p>='0'&&*p<='9'&&n<=200)n=n*10+*p++-'0';
   return !*p&&n>=10&&n<=200&&n%10==0?n:50;
  }
 }
 return 50;
}
int wheel_menu_step(int *carry,int raw,int threshold){
 if(raw>100||raw< -100||threshold<=0){*carry=0;return 0;}
 int delta=-raw*16;
 if((delta>0&&*carry<0)||(delta<0&&*carry>0))*carry=0;
 *carry+=delta;
 int step=*carry/threshold;
 *carry%=threshold;
 return step;
}
