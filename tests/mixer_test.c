/* Exercise the actual mixer without opening a device. The unused ALSA
 * and platform functions are discarded by the host linker's section GC. */
#include "../src/sound.c"
#include <assert.h>

int main(void){
 static const uint8_t samples[]={255,192,64,0};
 Sound source={samples,sizeof samples,RATE};
 int16_t out[2*CHUNK];
 snd.running=1;
 int c=snd_play(&source,256,0,1);
 assert(c>=0);
 mix(out,1);
 assert(out[0]==127*128&&out[1]==out[0]);
 uint64_t pos=chan[c].pos;
 snd_pause(c,1);
 mix(out,4);
 for(int i=0;i<8;i++)assert(out[i]==0);
 assert(chan[c].pos==pos);
 snd_pause(c,0);
 mix(out,1);
 assert(out[0]==64*128&&chan[c].pos==pos+65536u);
 snd_set(c,0,0);
 mix(out,1);
 assert(out[0]==0&&chan[c].pos==pos+2*65536u);
 snd_stop(c);
 int next=snd_play(&source,128,0,1);
 assert(next==c&&!chan[next].paused);
 mix(out,1);
 assert(out[0]==127*64);
 snd_stop_all();
 Sound tiny={samples,1,48000};
 int tiny_ch=snd_play(&tiny,256,0,1);assert(tiny_ch>=0);
 mix(out,CHUNK);
 for(unsigned i=0;i<2*CHUNK;i++)assert(out[i]==127*128);
 snd_stop_all();
 Sound invalid={samples,1,0};assert(snd_play(&invalid,256,0,1)<0);
 mix(out,1);
 assert(out[0]==0&&out[1]==0);
 return 0;
}
