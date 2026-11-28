#include "wheel.h"
#include <assert.h>
#include <string.h>
static int parse(const char *s){
 FILE *f=tmpfile();assert(f);
 assert(fwrite(s,1,strlen(s),f)==strlen(s));
 rewind(f);int n=wheel_config(f);fclose(f);return n;
}
int main(void){
 assert(wheel_threshold(50)==448);
 assert(wheel_threshold(100)==224);
 assert(wheel_threshold(200)==112);
 assert(wheel_threshold(10)==2240);
 assert(wheel_threshold(150)==149);
 assert(wheel_threshold(51)==448);
 assert(wheel_config(0)==50);
 assert(parse("[Q2POD]\nWHEELSENSITIVITY=100\n")==100);
 assert(parse("[OTHER]\nWHEELSENSITIVITY=200\n")==50);
 assert(parse("[Q2POD]\nWHEELSENSITIVITY=050\n")==50);
 assert(parse("[Q2POD]\r\nWHEELSENSITIVITY=200\r\n")==200);
 int carry=0;
 assert(wheel_menu_step(&carry,-12,448)==0);
 assert(wheel_menu_step(&carry,-16,448)==1&&carry==0);
 assert(wheel_menu_step(&carry,-20,448)==0);
 assert(wheel_menu_step(&carry,8,448)==0&&carry==-128);
 assert(wheel_menu_step(&carry,20,448)==-1&&carry==0);
 assert(wheel_menu_step(&carry,-84,448)==3);
 return 0;
}
