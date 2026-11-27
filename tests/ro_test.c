#include "ro.h"
#include <assert.h>
#include <string.h>
int main(void){uint8_t b[90]={0};Resource r;
 assert(!ro_get(b,sizeof b,"aPLN",1,&r));
 memcpy(b+60,"RESOpRES",8);b[77]=1;memcpy(b+78,"aPLN",4);b[83]=1;b[87]=88;
 assert(ro_get(b,sizeof b,"aPLN",1,&r)&&r.size==2);
 b[87]=91;assert(!ro_get(b,sizeof b,"aPLN",1,&r));return 0;}
