#include "ps.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
void logf_(const char *fmt,...){(void)fmt;}
static void *read_fixed(void *arg){
 Zip *z=zip_open(arg);assert(z);
 for(int i=0;i<30;i++){
  unsigned n=0;uint8_t *data=zip_read(z,"FIXED.BIN",&n);
  assert(data&&n==4096);
  for(unsigned j=0;j<n;j++)assert(data[j]==(j%17));
  free(data);
 }
 zip_close(z);return 0;
}
int main(int argc,char **argv){
 assert(argc==9);
 pthread_t a,b;
 assert(!pthread_create(&a,0,read_fixed,argv[1]));
 assert(!pthread_create(&b,0,read_fixed,argv[1]));
 assert(!pthread_join(a,0)&&!pthread_join(b,0));
 Zip *z=zip_open(argv[1]);assert(z);
 unsigned n=9;
 uint8_t *p=zip_read(z,"stored.bin",&n);assert(p&&n==3&&!memcmp(p,"abc",3));free(p);
 p=zip_read(z,"dynamic.bin",&n);assert(p&&n==8192);
 for(unsigned j=0;j<n;j++)assert(p[j]==(j%23));
 free(p);
 p=zip_read(z,"empty.bin",&n);assert(p&&n==0);free(p);
 assert(!zip_read(z,"missing",&n)&&n==0);zip_close(z);
 /* Structurally valid directory, but invalid member. */
 for(int i=2;i<=5;i++){
  z=zip_open(argv[i]);assert(z);n=9;
  assert(!zip_read(z,"stored.bin",&n)&&n==0);zip_close(z);
 }
 /* Malformed directory, truncated archive and non-ZIP input. */
 for(int i=6;i<=8;i++)assert(!zip_open(argv[i]));
 return 0;
}
