/* Exercise actual adventure persistence in an isolated host directory. */
#include "../src/game.c"
#include <assert.h>
void logf_(const char *fmt,...){(void)fmt;}
int main(void){
 char dir[]="/tmp/q2-zuma-save-XXXXXX";assert(mkdtemp(dir)&&!chdir(dir));
 level_count=76;tracks=1;stage_colors=4;
 Progress p={3,1000,3,1200,0};Resume state={0};
 state.level=3;state.start_score=1000;state.score=1200;state.lives=3;
 state.tracks=1;state.random_seed=123;state.chains[0].count=2;
 state.chains[0].head=60;state.chains[0].dist[0]=60;state.chains[0].dist[1]=40;
 assert(resume_valid(&state,3,1000,3));
 state.chains[0].dist[1]=59;assert(!resume_valid(&state,3,1000,3));state.chains[0].dist[1]=40;
 /* Import old checkpoint and old resume. */
 unsigned v[]={0x5a554d31u,3,1000,3,1200,0};
 FILE *f=fopen("zuma.save","wb");assert(f&&fwrite(v,sizeof v,1,f)==1&&!fclose(f));
 assert(resume_write("zuma.resume","zuma.resume.tmp",&state,sizeof state));
 Progress q=progress_load();assert(q.level==3&&snapshot_present&&loaded_snapshot.score==1200);
 assert(progress_commit(p,&state));assert(access("zuma.resume",F_OK)!=0);
 q=progress_load();assert(q.level==3&&snapshot_present&&loaded_snapshot.score==1200);
 /* Separate old resume cannot resurrect once a checked checkpoint exists. */
 assert(resume_write("zuma.resume","zuma.resume.tmp",&state,sizeof state));
 progress_save(p);assert(!access("zuma.save.bak",F_OK));
 assert(resume_write("zuma.resume","zuma.resume.tmp",&state,sizeof state));
 q=progress_load();assert(q.level==3&&!snapshot_present);
 assert(progress_commit(p,&state));
 f=fopen("zuma.save","r+b");assert(f&&fseek(f,32,SEEK_SET)==0);assert(fputc(99,f)==99);fclose(f);
 q=progress_load();assert(q.level==3&&q.score==1000&&!snapshot_present);
 assert(progress_commit(p,&state));
 p.level=4;p.score=1200;progress_save(p);
 q=progress_load();assert(q.level==4&&q.score==1200&&!snapshot_present);
 settings_save();master_volume=0;settings_load();assert(master_volume==100);
 unlock_stage(4);unlock_load(0);assert(unlocked==4);
 challenge_record(3,800);memset(challenge_best,0,sizeof challenge_best);settings_load();assert(challenge_best[3]==800);
 const char *files[]={"zuma.save","zuma.save.bak","zuma.resume","zuma.settings","zuma.unlock","zuma.challenge"};
 for(unsigned i=0;i<sizeof files/sizeof files[0];i++)unlink(files[i]);
 assert(!chdir("/")&&!rmdir(dir));return 0;
}
