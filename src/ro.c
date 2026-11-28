#include "ro.h"
#include <string.h>
static unsigned be16(const uint8_t *p){return ((unsigned)p[0]<<8)|p[1];}
static unsigned be32(const uint8_t *p){return (be16(p)<<16)|be16(p+2);}
int ro_get(const uint8_t *d,unsigned n,const char kind[4],unsigned id,Resource *out){
 if(!d||!out||n<78||memcmp(d+60,"RESOpRES",8))return 0;
 unsigned count=be16(d+76),end=78+count*10;
 if(end>n)return 0;
 unsigned start=0,stop=n;
 for(unsigned i=0;i<count;i++){
  const uint8_t *e=d+78+10*i;
  unsigned o=be32(e+6);
  if(o<end||o>=n)return 0;
  if(!memcmp(e,kind,4)&&be16(e+4)==id)start=o;
 }
 if(!start)return 0;
 for(unsigned i=0;i<count;i++){unsigned o=be32(d+84+10*i);if(o>start&&o<stop)stop=o;}
 out->data=d+start;out->size=stop-start;return 1;
}
int ro_plane(Resource r,unsigned *w,unsigned *h,uint32_t pal[256],const uint8_t **pixels){
 if(r.size<532||be16(r.data)!=20||be16(r.data+16)!=8)return 0;
 *w=be16(r.data+10);*h=be16(r.data+12);
 if(!*w||!*h||*w>1024||*h>1024||r.size!=532+*w**h)return 0;
 for(unsigned i=0;i<256;i++){
  unsigned c=be16(r.data+20+i*2);
  pal[i]=0xff000000u|(((c>>12)&15)*17<<16)|(((c>>8)&15)*17<<8)|((c>>4)&15)*17;
 }
 *pixels=r.data+532;return 1;
}

/* 16-bit aBST: 512-byte palette, 12-byte descriptors, then row runs
 * and little-endian packed color words. Zero pairs are padding. */
static int sprite_decode(Resource bank,unsigned id,uint32_t *out,unsigned cap,unsigned *w,unsigned *h,int palette_le){
 if(!bank.data||bank.size<528||!out||!w||!h)return 0;
 const uint8_t *d=bank.data;
 unsigned depth=be16(d+12);
 if(be16(d)!=16||(depth!=0x1000&&depth!=0x0800))return 0;
 unsigned stride=depth==0x1000?2:1;
 unsigned n=be16(d+10),off=528+12*n;
 if(off>bank.size)return 0;
 for(unsigned i=0;i<n;i++){
  const uint8_t *e=d+528+12*i;
  unsigned width=be16(e+2),height=be16(e+4),rs=be16(e+8),ps=be16(e+10);
  if(rs>bank.size-off||ps>bank.size-off-rs)return 0;
  if(be16(e)==id){
   if(!width||!height||width>1024||height>1024||width*height>cap||be16(e+6)!=256)return 0;
   memset(out,0,width*height*sizeof(*out));
   const uint8_t *rows=d+off,*pixels=rows+rs;
   unsigned ri=0,pi=0;
   for(unsigned y=0;y<height;y++){
    unsigned x=0;
    while(x<width){
     if(rs-ri<2)return 0;
     unsigned skip=rows[ri++],run=rows[ri++];
     if(skip>width-x)return 0;
     x+=skip;
     if(run>width-x||run>(ps-pi)/stride)return 0;
     for(unsigned j=0;j<run;j++){
      if(stride==2){
       unsigned a=pixels[pi++],b=pixels[pi++];
       out[y*width+x++]=((a&15)*17u<<24)|((a>>4)*17u<<16)|((b>>4)*17u<<8)|((b&15)*17u);
      }else{
       const uint8_t *entry=d+16+pixels[pi++]*2;
       unsigned c=palette_le?((unsigned)entry[1]<<8)|entry[0]:be16(entry);
       out[y*width+x++]=((c&15)*17u<<24)|((c>>12)*17u<<16)|(((c>>8)&15)*17u<<8)|(((c>>4)&15)*17u);
      }
     }
    }
   }
   *w=width;*h=height;return 1;
  }
  off+=rs+ps;
 }
 return 0;
}

int ro_sprite(Resource bank,unsigned id,uint32_t *out,unsigned cap,unsigned *w,unsigned *h){return sprite_decode(bank,id,out,cap,w,h,0);}
int ro_sprite_menu(Resource bank,unsigned id,uint32_t *out,unsigned cap,unsigned *w,unsigned *h){return sprite_decode(bank,id,out,cap,w,h,1);}
