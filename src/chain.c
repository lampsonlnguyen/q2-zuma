#include "chain.h"
static float minf(float a,float b){return a<b?a:b;}
void chain_close_gaps(float *d,const unsigned char *b,int n,float dt){
 if(dt<=0)return;
 /* First remove overlaps, preserving leading positions. */
 for(int i=1;i<n;i++)if(d[i]>d[i-1]-20)d[i]=d[i-1]-20;
 /* Process from tail to head, translating whole contiguous segments. */
 for(int i=n-1;i>0;i--){
  float gap=d[i-1]-d[i]-20;
  if(gap<=0)continue;
  if(b[i-1]==b[i]){
   int first=i-1;
   while(first>0&&d[first-1]-d[first]<=20.01f)first--;
   float amount=minf(gap,150*dt);
   for(int j=first;j<i;j++)d[j]-=amount;
  }else{
   int last=i;
   while(last+1<n&&d[last]-d[last+1]<=20.01f)last++;
   float amount=minf(gap,55*dt);
   for(int j=i;j<=last;j++)d[j]+=amount;
  }
 }
}
float chain_hit_time(float dx,float dy,float vx,float vy,float r){
 float c=dx*dx+dy*dy-r*r;
 if(c<=0)return 0;
 float a=vx*vx+vy*vy,b=dx*vx+dy*vy;
 if(a<=0||b>=0)return -1;
 float disc=b*b-a*c;
 if(disc<0)return -1;
 float t=c/(-b+__builtin_sqrtf(disc));
 return t>=0&&t<=1?t:-1;
}

int chain_run(const float *d,const unsigned char *b,int n,int i,int *lo,int *hi){
 *lo=0;*hi=-1;
 if(i<0||i>=n)return 0;
 int l=i,h=i;
 while(l>0&&b[l-1]==b[i]&&d[l-1]-d[l]<=21.0f)l--;
 while(h+1<n&&b[h+1]==b[i]&&d[h]-d[h+1]<=21.0f)h++;
 *lo=l;*hi=h;return h-l+1;
}
int chain_first_match(const float *d,const unsigned char *b,int n,int *lo,int *hi){
 for(int i=0;i<n;){
  int len=chain_run(d,b,n,i,lo,hi);
  if(len>=3)return len;
  i=*hi+1;
 }
 *lo=0;*hi=-1;return 0;
}

/* A logical gap can close before insertion offsets have settled.  Keep
 * these checks in track coordinates so nearby loops do not become neighbors. */
static int connected(const float *d,const float *offset,int i){
 return d[i-1]-d[i]<=21.0f &&
  (!offset||(d[i-1]+offset[i-1])-(d[i]+offset[i])<=21.0f);
}
int chain_reconnect_match(const float *d,const float *offset,const unsigned char *b,int n,int *lo,int *hi){
 for(int i=0;i<n;){
  int end=i;
  while(end+1<n&&b[end+1]==b[i]&&connected(d,offset,end+1))end++;
  if(end-i>=2){*lo=i;*hi=end;return end-i+1;}
  i=end+1;
 }
 *lo=0;*hi=-1;return 0;
}
int chain_has_gap(const float *d,const float *offset,int n){
 for(int i=1;i<n;i++)if(!connected(d,offset,i))return 1;
 return 0;
}

unsigned chain_color_mask(const unsigned char *balls,int count,unsigned colors){
 unsigned mask=0;
 if(colors>6)colors=6;
 for(int i=0;i<count;i++)if(balls[i]<colors)mask|=1u<<balls[i];
 return mask;
}
unsigned chain_choose_color(unsigned mask,unsigned colors,unsigned draw){
 if(!colors||colors>6)return 0;
 mask&=(1u<<colors)-1;
 if(!mask)return draw%colors;
 unsigned count=0;
 for(unsigned i=0;i<colors;i++)if(mask&(1u<<i))count++;
 draw%=count;
 for(unsigned i=0;i<colors;i++)if(mask&(1u<<i)){
  if(!draw)return i;
  draw--;
 }
 return 0;
}

unsigned chain_mark_blast(const ChainPoint *points,const unsigned char *visible,
 unsigned char *marked,int count,ChainPoint center,float radius){
 if(radius<=0)return 0;
 float r2=radius*radius;
 unsigned added=0;
 for(int i=0;i<count;i++){
  if(!visible[i]||marked[i])continue;
  float dx=points[i].x-center.x,dy=points[i].y-center.y;
  if(dx*dx+dy*dy<=r2){marked[i]=1;added++;}
 }
 return added;
}

ChainPoint chain_track_point(const ChainPoint *path,int n,float d){
 if(n<=0)return (ChainPoint){0,0};
 if(d<=0)return path[0];
 if(d>=n-1)return path[n-1];
 int i=(int)d;float f=d-i;
 return (ChainPoint){path[i].x+(path[i+1].x-path[i].x)*f,
                     path[i].y+(path[i+1].y-path[i].y)*f};
}
int chain_track_visible(const unsigned char *hidden,int n,float d){
 return d>=0&&d<n&&(!hidden||!hidden[(int)d]);
}
static float maxf(float a,float b){return a>b?a:b;}
static float absf(float v){return v<0?-v:v;}
static float relative_hit(ChainPoint a,ChainPoint b,ChainPoint p,ChainPoint q,float r){
 float x=a.x-p.x,y=a.y-p.y;
 float vx=(b.x-a.x)-(q.x-p.x),vy=(b.y-a.y)-(q.y-p.y);
 if(absf(x)>r+absf(vx)||absf(y)>r+absf(vy))return -1;
 return chain_hit_time(x,y,vx,vy,r);
}
static ChainPoint lerp(ChainPoint a,ChainPoint b,float t){
 return (ChainPoint){a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
}
float chain_track_hit(const ChainPoint *path,const unsigned char *hidden,int n,
 float from,float to,ChainPoint a,ChainPoint b,float r){
 if(n<=0||r<=0)return -1;
 float travel=to-from;
 if(travel==0){
  if(!chain_track_visible(hidden,n,from))return -1;
  ChainPoint p=chain_track_point(path,n,from);
  return relative_hit(a,b,p,p,r);
 }
 float low=maxf(0,minf(from,to)),high=minf((float)n,maxf(from,to));
 if(low>high||low>=n||high<0)return -1;
 /* Walk the actual path segments, not a chord across a bend. Clip each
  * segment to this frame's movement and to the visible sample interval. */
 int first=(int)low,last=(int)high;
 if(last>=n)last=n-1;
 float best=2;
 for(int i=first;i<=last;i++){
  if(hidden&&hidden[i])continue;
  float u=(maxf(low,(float)i)-from)/travel;
  float v=(minf(high,(float)(i+1))-from)/travel;
  float start=maxf(0,minf(u,v)),end=minf(1,maxf(u,v));
  if(start>end||start>=best)continue;
  float d0=from+travel*start,d1=from+travel*end;
  if(start==end&&!chain_track_visible(hidden,n,d0))continue;
  ChainPoint p=chain_track_point(path,n,d0),q=chain_track_point(path,n,d1);
  float hit=relative_hit(lerp(a,b,start),lerp(a,b,end),p,q,r);
  if(hit<0)continue;
  /* Do not accept a tangent exactly at the exit into a hidden interval. */
  if(hit>=1&&!chain_track_visible(hidden,n,d1))continue;
  float at=start+(end-start)*hit;
  if(at<best)best=at;
 }
 return best<=1?best:-1;
}

void chain_build_bounds(const ChainPoint *path,int n,ChainBounds *bounds){
 for(int i=0;i<n;i+=CHAIN_BOUND_BLOCK){
  ChainPoint p=path[i];
  ChainBounds b={p.x,p.y,p.x,p.y};
  int end=i+CHAIN_BOUND_BLOCK<n?i+CHAIN_BOUND_BLOCK:n;
  for(int j=i+1;j<end;j++){
   p=path[j];b.minx=minf(b.minx,p.x);b.miny=minf(b.miny,p.y);
   b.maxx=maxf(b.maxx,p.x);b.maxy=maxf(b.maxy,p.y);
  }
  bounds[i/CHAIN_BOUND_BLOCK]=b;
 }
}
float chain_track_hit_fast(const ChainPoint *path,const unsigned char *hidden,int n,
 const ChainBounds *bounds,float from,float to,ChainPoint a,ChainPoint b,float radius){
 if(n<=0||radius<=0)return -1;
 float low=minf(from,to),high=maxf(from,to);
 if(high<0||low>=n)return -1;
 /* Conservative broad phase: include both endpoints of every interpolation
  * segment, even at a block boundary. No approximation of collision time. */
 if(bounds){
  int first=(int)maxf(0,low)/CHAIN_BOUND_BLOCK;
  int last=(int)minf((float)(n-1),high+1)/CHAIN_BOUND_BLOCK;
  float minx=minf(a.x,b.x)-radius-0.01f,maxx=maxf(a.x,b.x)+radius+0.01f;
  float miny=minf(a.y,b.y)-radius-0.01f,maxy=maxf(a.y,b.y)+radius+0.01f;
  int possible=0;
  for(int i=first;i<=last;i++){
   const ChainBounds *q=&bounds[i];
   /* Interpolation may bridge adjacent blocks. Union neighboring bounds,
    * rather than testing disjoint rectangles independently. */
   float x0=q->minx,y0=q->miny,x1=q->maxx,y1=q->maxy;
   if(i<last){
    const ChainBounds *next=&bounds[i+1];
    x0=minf(x0,next->minx);y0=minf(y0,next->miny);
    x1=maxf(x1,next->maxx);y1=maxf(y1,next->maxy);
   }
   if(x1>=minx&&x0<=maxx&&y1>=miny&&y0<=maxy){possible=1;break;}
  }
  if(!possible)return -1;
 }
 return chain_track_hit(path,hidden,n,from,to,a,b,radius);
}
