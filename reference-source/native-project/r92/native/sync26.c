/* Executed on the engine update thread. Ownership and object bounds are
 * checked before traversing the player's existing HQ; no heroes are added. */
static int sync_read26(uptr base,const char *name,u32 *data,usize count){
 void *(*open)(const char *,const char *)=(void *)(base+0x1757438);
 usize (*read)(void *,usize,usize,void *)=*(void **)(base+0x8efe50);
 int (*close)(void *)=*(void **)(base+0x8f2008);
 void *f=open(name,"rb");if(!f)return 0;
 usize got=read(data,4,count,f);close(f);return got==count;
}
static void sync_ack26(uptr base,u32 hash){
 void *(*open)(const char *,const char *)=(void *)(base+0x1757438);
 usize (*write)(const void *,usize,usize,void *)=*(void **)(base+0x8f0878);
 int (*close)(void *)=*(void **)(base+0x8f2008);
 u32 data[3]={0x36324c4a,hash,hash^0x95ae3c17u};
 void *f=open("ttzl-refit.ack","wb");if(f){write(data,4,3,f);close(f);}
}
__attribute__((noinline)) static void sync_existing26(void *game,uptr base,JunlueSpeed *s){
 if(!PUF_AUTOMATIC_LEGACY_PRESETS73){s->sync_status=0;s->gate_manager=0;s->gate_ready=0;return;}
 /* Match Game::update's own active guard before touching startup objects.
  * This flag is engine lifecycle state, not whether a battle is in progress. */
 if(!game||!word(game,0x90)){s->sync_status=5;s->gate_manager=0;s->gate_ready=0;return;}
 if(++s->sync_poll%60!=1)return;
 if(!game||!field(game,0x168))return;
 /* Stock Headquarters::save checks +0x28 (loaded) and +0x29 (save busy).
  * Obtain the registered component through the stock lookup, just as the
  * game's own save code does; no partially initialized session traversal. */
 void *(*component)(void *,const char *)=(void *)(base+0x1dd674);
 void *headquarters=component(game,"Headquarters");
 if(!headquarters||field(headquarters,8)!=game||!*((unsigned char *)headquarters+0x28)||*((unsigned char *)headquarters+0x29)){
  s->sync_status=5;s->gate_manager=0;s->gate_ready=0;return;
 }
 void *state=field(game,0x2f8);if(!state)return;
 void *hq=field(state,0x70);if(!hq||!field(hq,0x70))return;
 void *manager=field(hq,0x80);if(!manager||field(manager,0)!=game)return;
 void **begin=field(manager,0x10),**end=field(manager,0x18);
 if(!begin||(uptr)end<(uptr)begin||(uptr)(end-begin)>512)return;
 u32 count=(u32)(end-begin);if(!count)return;
 /* Require the same completed HQ on two separated update passes. */
 if(s->gate_manager!=(uptr)manager||s->gate_count!=count){s->gate_manager=(uptr)manager;s->gate_count=count;s->gate_ready=1;s->sync_status=5;return;}
 if(s->gate_ready<2)s->gate_ready++;
 u32 paused[2];if(sync_read26(base,"ttzl-refit.pause",paused,2)&&paused[0]==0x36324c4a){s->sync_status=3;return;}
 Options o=options(base);u32 config_hash=hash32(&o,sizeof(o)-4);
 /* Skin changes run their own selection/cache path. Reapplying every preset
  * here replaced the skin's chosen skills and washed custom selections. */
 u32 runtime_hash=config_hash;
 if(s->sync_manager==(uptr)manager&&s->sync_count==count&&s->sync_config_hash==runtime_hash)return;
 if(!(o.flags&24)||!o.skills){s->sync_status=0;return;}
 u32 ready[2];
 if(!sync_read26(base,"ttzl-refit.ready",ready,2)||ready[0]!=0x36324c4a||ready[1]!=0x59524459){s->sync_status=1;return;}
 u32 ack[3];int full=(o.flags&16)&&!(sync_read26(base,"ttzl-refit.ack",ack,3)&&ack[0]==0x36324c4a&&ack[1]==config_hash&&ack[2]==(config_hash^0x95ae3c17u));
 if(!full&&!(o.flags&8))return;
 u32 changed=0,skipped=0,failed=0,sample_other=2;
 __atomic_store_n(&s->sample_ready,0,__ATOMIC_RELEASE);
 for(u32 i=0;i<8;i++){s->samples[i].id=0;s->samples[i].before=0;s->samples[i].after=0;s->samples[i].signature=0;}
 for(u32 i=0;i<count;i++){
  void *g=begin[i];if(!g){skipped++;continue;}
  void *definition=field(g,0x78);if(!definition){skipped++;continue;}
  u32 id=word(definition,0);
  /* Definition may be a skin. Its base ID lives in the audited preset. */
  u32 lo=0,hi=sizeof(presets10)/sizeof(presets10[0]);
  while(lo<hi){u32 mid=lo+(hi-lo)/2;if(presets10[mid].id<id)lo=mid+1;else hi=mid;}
  if(lo<sizeof(presets10)/sizeof(presets10[0])&&presets10[lo].id==id)id=presets10[lo].base_id;
  void **old_begin=field(g,0xb0),**old_end=field(g,0xb8);
  u32 old_count=old_begin&&old_end>=old_begin&&(uptr)(old_end-old_begin)<=8?(u32)(old_end-old_begin):0;
  int result=apply_profile26(g,id,manager,base,o,!full);
  if(result>0){
   u32 at=id==1225?0:id==1005?1:sample_other++;
   void **now_begin=field(g,0xb0),**now_end=field(g,0xb8);
   if(at<8&&now_begin&&now_end>=now_begin&&(uptr)(now_end-now_begin)<=8){
    s->samples[at].id=id;s->samples[at].before=old_count;s->samples[at].after=(u32)(now_end-now_begin);
    s->samples[at].signature=now_end>now_begin&&now_begin[0]?word(now_begin[0],0):0;
   }
  }
  if(result>0)changed++;else if(result<0)failed++;else skipped++;
 }
 if(!changed&&!failed){s->sync_status=4;return;}
 if(full&&!failed)sync_ack26(base,config_hash);
 s->sync_manager=(uptr)manager;s->sync_count=count;s->sync_config_hash=runtime_hash;
 s->sync_changed=changed;s->sync_skipped=skipped;s->sync_failed=failed;s->sync_status=2;
 __atomic_store_n(&s->sample_ready,1,__ATOMIC_RELEASE);
 __atomic_fetch_add(&s->sync_seq,1,__ATOMIC_RELEASE);
}
