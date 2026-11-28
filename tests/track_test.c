#include "track.h"
#include <assert.h>
int main(void){
 uint8_t d[]={10,0,0,0,0,0,1,0,0,0,1,0,2,0,0,0,5,0,0,0,12,0,0,0,17,0,0,0};
 TrackLayout t;
 assert(track_layout(d,sizeof d,20,&t)&&t.split==10&&t.count==2);
 assert(!track_hidden(&t,1)&&track_hidden(&t,2)&&track_hidden(&t,4)&&!track_hidden(&t,5));
 assert(track_hidden(&t,12)&&!track_hidden(&t,17));
 assert(!track_layout(d,sizeof d-1,20,&t));
 d[20]=9;assert(!track_layout(d,sizeof d,20,&t));
 return 0;
}
