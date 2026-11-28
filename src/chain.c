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
