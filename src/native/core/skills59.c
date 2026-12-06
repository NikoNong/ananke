/* Skill UI and skin caches: keep holes, levels and all eight choices. */
#include "search48.h"
#include "person_art74.h"
extern qs_u32 search_id48(void *);
static qs_uptr p(void *v,qs_uptr o){return *(qs_uptr *)((qs_uptr)v+o);}
static qs_u32 w(void *v,qs_uptr o){return *(qs_u32 *)((qs_uptr)v+o);}
static int size59(void *v,qs_uptr o){
 qs_uptr a=p(v,o),z=p(v,o+8),c=p(v,o+16);
 return z>=a&&c>=z&&(z-a)%8==0&&(z-a)/8<=8?(int)((z-a)/8):-1;
}
int skill_slots59(void *g){
 if(!g)return 0;
 /* Display the complete live vector. Legacy cache writers retain their own
  * eight-slot guard and are not enabled by the display hook. */
 qs_uptr a=p(g,0xb0),z=p(g,0xb8),c=p(g,0xc0);
 int have=z>=a&&c>=z&&(z-a)%8==0&&(z-a)/8<=128?(int)((z-a)/8):0;
 /* The definition vector can also exceed the legacy skin-cache limit.
  * Empty learned slots must remain reachable without writing a new skill. */
 int slots=0;void *d=(void *)p(g,0x78);
 if(d){qs_uptr da=p(d,0x88),dz=p(d,0x90),dc=p(d,0x98);
  if(dz>=da&&dc>=dz&&(dz-da)%8==0&&(dz-da)/8<=128)slots=(int)((dz-da)/8);}
 return have>slots?have:slots>0?slots:0;
}
int identity59(qs_uptr b){
 (void)b;return 1;
 void *f=((void *(*)(const char *,const char *))(b+0x1757438))("ttzl-junlue.id","rb");if(!f)return 0;
 unsigned char v[9];qs_uptr n=((qs_uptr (*)(void *,qs_uptr,qs_uptr,void *))p((void *)b,0x8efe50))(v,1,9,f);
 ((int (*)(void *))p((void *)b,0x8f2008))(f);
 const char tag[8]={'J','L','2','6','J','L','I','D'};
 if(n!=8)return 0;for(unsigned i=0;i<8;i++)if(v[i]!=(unsigned char)tag[i])return 0;return 1;
}
qs_u32 skin_key59(void *g,void *d,qs_uptr b){
 qs_u32 id=search_id48(g);if(!id||!d)return 0;
 qs_u32 n=w((void *)b,0x15b0000),*ids=(void *)p((void *)b,0x1e40050);
 qs_uptr *clones=(void *)p((void *)b,0x1e400a8);unsigned char *modes=(void *)p((void *)b,0x1e40078);
 if(n&&n<=256&&ids&&modes)for(unsigned i=0;i<n;i++){
  if((clones&&clones[i]==(qs_uptr)d)||ids[i]==w(d,0)){
   if((modes[i]|4)!=5)return 0x73000000u|ids[i];break;
  }
 }
 return 0x72000000u|id;
}
static qs_u32 hash59(qs_u32 *ids){
 qs_u32 h=2166136261u;for(unsigned i=0;i<5;i++)for(unsigned j=0;j<4;j++)h=(h^((ids[i]>>(8*j))&255u))*16777619u;return h;
}
static void dirty59(qs_uptr b){((void (*)(void))(b+0x60d22c))();}
int skill_progress59(qs_u32 id,qs_uptr b,int mark){
 if(!id||id>=0x1000000u)return 0;
 qs_u32 *r=((qs_u32 *(*)(qs_u32,int))(b+0x1b4319c))(0x7e000000u|id,mark);
 if(!r)return 0;
 if(mark){r[1]=0x5932304au;r[2]=id;r[3]=r[1]^id;r[4]=0;r[5]=0;dirty59(b);return 1;}
 return r[1]==0x5932304au&&r[2]==id&&r[3]==(r[1]^id);
}
int owned59(void *g,qs_uptr b){
 void *game=((void *(*)(void))(b+0x1dcb3c))();
 void *state=game?(void *)p(game,0x2f8):0,*hq=state?(void *)p(state,0x70):0;
 void *manager=hq?(void *)p(hq,0x80):0;if(!manager)return 0;
 qs_uptr a=p(manager,0x10),z=p(manager,0x18);
 if(!a||z<a||(z-a)%8||(z-a)/8>8192)return 0;
 for(;a<z;a+=8)if(((p((void *)a,0)^(qs_uptr)g)&0x00fffffffffffffful)==0)return 1;
 return 0;
}
/* Keep the visible capacity when the last learned skill is washed away.
 * Preview generals never write owned caches. Old five-slot records still fit
 * the stock format, while the extra record is only meaningful with its hash. */
int skin_save59(void *g,void *d,qs_uptr b){
 if(!g||!d)return 0;int have=size59(g,0xb0),n=skill_slots59(g);
 if(have<0||n>8||!identity59(b)||!owned59(g,b))return 0;
 qs_u32 key=skin_key59(g,d,b),ids[8]={0};if(!key)return 0;
 void **skills=(void *)p(g,0xb0);
 for(int i=0;i<have;i++){if(skills[i])ids[i]=w(skills[i],0);if(ids[i]>=0x1000000u)return 0;}
 qs_u32 *(*get)(qs_u32,int)=(void *)(b+0x1b4319c);
 /* Allocation can relocate the original cache vector; reacquire both rows. */
 if(!get(key,1)||(n>5&&!get(key+0x0a000000u,1)))return 0;
 qs_u32 *first=get(key,0),*extra=get(key+0x0a000000u,0);if(!first||(n>5&&!extra))return 0;
 qs_u32 primary[5],overflow[5]={0};
 for(unsigned i=0;i<5;i++)primary[i]=ids[i];primary[4]|=(qs_u32)(n>5?6:n+1)<<24;
 if(n>5){for(unsigned i=0;i<3;i++)overflow[i]=ids[5+i];overflow[3]=hash59(ids);overflow[4]=0x48480000u|(unsigned)n;}
 int changed=0;
 for(unsigned i=0;i<5;i++){
  if(first[1+i]!=primary[i]){first[1+i]=primary[i];changed=1;}
  if(extra&&extra[1+i]!=overflow[i]){extra[1+i]=overflow[i];changed=1;}
 }
 if(changed)dirty59(b);return 1;
}
static int read59(qs_u32 key,qs_uptr b,qs_u32 *ids){
 qs_u32 *(*get)(qs_u32,int)=(void *)(b+0x1b4319c);
 qs_u32 *r=get(key,0);if(!r||r[0]!=key)return -1;
 unsigned count=r[5]>>24;if(count<1||count>6)return -1;count--;
 for(unsigned i=0;i<count;i++)ids[i]=r[i+1]&0xffffffu;
 qs_u32 *extra=get(key+0x0a000000u,0);
 if(extra&&extra[0]==key+0x0a000000u&&(extra[5]&0xffffff00u)==0x48480000u){
  unsigned n=extra[5]&255u;if(count!=5||n<6||n>8||extra[4]!=hash59(ids))return -1;
  for(unsigned i=5;i<n;i++){ids[i]=extra[i-4];if(ids[i]>=0x1000000u)return -1;}count=n;
 }
 return (int)count;
}
void *family59(void *s){
 for(unsigned i=0;i<16&&s;i++){void *t=(void *)p(s,0x68);if(!t||t==s||w(t,0)==w(s,0))break;s=t;}return s;
}
/* The stock apply path has five-element stack arrays. This bounded replacement
 * runs only on the expanded-vector branch, after stock selection/ownership. */
int skin_apply59(void *g,void *d,int unowned,qs_uptr b){
 if(!g||!d||!identity59(b))return 0;int n=size59(d,0x88),have=size59(g,0xb0);if(n<0||have<0)return 0;
 void **defaults=(void *)p(d,0x88),**before=(void *)p(g,0xb0),*out[8]={0};qs_u32 ids[8]={0};
 int cached=unowned?-1:read59(skin_key59(g,d,b),b,ids);
 /* The reviewed branch lives in the owned save, while the 11.14 definition
  * remains unchanged. A valid six/eight-slot receipt is sufficient even if
  * that original definition still has five slots. Previews keep stock rules. */
 int reviewed=0;
 if(!unowned&&cached>0&&ids[0]==1000000u+search_id48(g))
  for(unsigned i=0;i<sizeof(person_art74)/sizeof(person_art74[0]);i++)if(ids[0]==person_art74[i][0]){reviewed=1;break;}
 if(n<6&&cached<6&&!reviewed)return 0;
 void *game=((void *(*)(void))(b+0x1dcb3c))(),*cfg=game?(void *)p(game,0x168):0;if(!cfg)return 0;
 int defined=n;unsigned fill=0;
 if(cached>n)n=cached;
 for(int i=0;i<n;i++){
  if(cached>=0){
   if(i<cached){out[i]=ids[i]?((void *(*)(void *,qs_u32))(b+0x19bea4))(cfg,ids[i]):0;if(ids[i]&&(!out[i]||w(out[i],0)!=ids[i]))return 0;}
   else fill|=1u<<i;
  }else{
   out[i]=defaults[i];
   void *earned=0;
   if(!unowned&&out[i])for(int j=0;j<have;j++)if(before[j]&&family59(before[j])==family59(out[i])){
    /* Keep the highest earned grade even in an old duplicated record. */
    if(!earned||w(before[j],0x28)>w(earned,0x28))earned=before[j];
   }
   if(earned)out[i]=earned;
  }
  if(out[i])for(int j=0;j<i;j++)if(out[j]&&family59(out[j])==family59(out[i])){
   if(w(out[i],0x28)>w(out[j],0x28))out[j]=out[i];
   out[i]=0;fill|=1u<<i;break;
  }
 }
 /* Old five-slot caches precede the inserted signature slot. Match missing
  * families, not array positions; never refill deliberately washed slots.
  * A common icon Type is not an upgrade relationship. */
 for(int k=0;k<defined&&fill;k++)if(defaults[k]){
  int present=0;for(int j=0;j<n;j++)if(out[j]&&family59(out[j])==family59(defaults[k])){present=1;break;}
  if(present)continue;
  for(int i=0;i<n;i++)if(fill&(1u<<i)){out[i]=defaults[k];fill&=~(1u<<i);break;}
 }
 qs_uptr cap=p(g,0xc0);void **target=before;
 if((cap-(qs_uptr)before)/8<(unsigned)n){target=((void *(*)(qs_uptr))(b+0x158ee0))(n*8);if(!target)return 0;}
 for(int i=0;i<n;i++)target[i]=out[i];
 if(target!=before){*(void ***)((qs_uptr)g+0xb0)=target;*(void ***)((qs_uptr)g+0xc0)=target+n;((void (*)(void *))(b+0x159f50))(before);}
 *(void ***)((qs_uptr)g+0xb8)=target+n;return 1;
}
