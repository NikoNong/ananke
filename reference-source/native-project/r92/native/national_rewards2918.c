#pragma clang section text=".text2913" rodata=".rodata2913"
/* National rewards 2.9.18. The existing native HQ owns claim durability and
 * the original achievement transaction owns all resource limits and grants.
 * A failed post-grant checkpoint never rolls RAM back over a possibly written
 * primary HQ: retain the complete awarded+claimed state and retry SAVE ONLY. */
#include "national_rewards2918.h"
#include "faction_profile2913.h"
#include "national_rewards2918_data.inc"
extern int equipment_checkpoint107(R92P kernel,R92P base);
typedef struct { R92U magic,busy,pending,id; R92P kernel,manager,row; } NationalRewardsState2918;
_Static_assert(sizeof(NationalRewardsState2918)<=16384,"national reward state exceeds assigned region");
static R92P clean(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr(R92P p,unsigned off){return p?clean(*(R92P*)(p+off)):0;}
static int integer(R92P p,unsigned off){return *(int*)(p+off);}
static NationalRewardsState2918 *state(R92P b){
 NationalRewardsState2918*s=(void*)(b+JL_NATIONAL_REWARDS2918);
 if(s->magic!=0x4e523138u){s->magic=0x4e523138u;s->busy=s->pending=s->id=0;s->kernel=s->manager=s->row=0;}
 return s;
}
int national_rewards_owns2918(R92U id){return id>=NR_FIRST2918&&id<=NR_LAST2918;}
static const NRDefinition2918 *definition(R92U id){return national_rewards_owns2918(id)?nr_definitions2918+id-NR_FIRST2918:0;}
const char*national_rewards_title2918(R92U id){const NRDefinition2918*d=definition(id);return d?d->title:"";}
const char*national_rewards_description2918(R92U id){const NRDefinition2918*d=definition(id);return d?d->description:"";}
static const NRContext2918*context(R92U era,R92U country){
 if(era>255||country>65535)return 0;
 unsigned lo=0,hi=sizeof(nr_contexts2918)/sizeof(*nr_contexts2918),key=(era<<16)|country;
 while(lo<hi){unsigned m=lo+(hi-lo)/2;const NRContext2918*r=nr_contexts2918+m;unsigned k=((unsigned)r->era<<16)|r->country;if(k<key)lo=m+1;else hi=m;}
 if(lo>=sizeof(nr_contexts2918)/sizeof(*nr_contexts2918))return 0;
 const NRContext2918*r=nr_contexts2918+lo;return r->era==era&&r->country==country?r:0;
}
static R92P manager(R92P kernel,const char*name,R92P b){R92P p=clean(((R92P(*)(R92P,const char*))(b+0x1dd674))(kernel,name));return p?p-8:0;}
static R92P record(R92P manager,R92U id){
 if(!manager)return 0;R92P p=ptr(manager,0x40),end=manager+0x40;
 for(unsigned i=0;p&&p!=end&&i<4096;i++){unsigned k=integer(p,0x20);if(k==id)return ptr(p,0x28);p=ptr(p,id<k?0:8);}return 0;
}
static int encoded(R92P p,R92U*out){
 unsigned*w=(void*)p,seed=w[4],v=w[seed&3]^(seed+0x24d4e5u),hash=0;
 for(unsigned i=0;i<4;i++)hash=hash*131+((v>>(8*i))&255);
 if((hash^(unsigned)p)!=w[5])return 0;*out=v;return 1;
}
static int record_valid(R92P r,unsigned id,const NRDefinition2918*d){
 R92P c=ptr(r,0);unsigned n;
 if(!r||!c||integer(r,8)!=(int)id||integer(c,0)!=(int)id||integer(c,4)||integer(c,0xc)!=NR_TYPE2918||integer(c,0x14)!=NR_TYPE2918||integer(c,0x18)!=1)return 0;
 if(!encoded(c+0x1c,&n)||n!=d->gold||!encoded(c+0x34,&n)||n||!encoded(c+0x68,&n)||n||!encoded(c+0x80,&n)||n)return 0;
 R92P first=ptr(c,0x50),last=ptr(c,0x58),cap=ptr(c,0x60);
 if(!first||last-first!=48||cap<last||!encoded(first,&n)||n!=d->item||!encoded(first+24,&n)||n!=d->count)return 0;
 int status=integer(r,0xc);return status>=-1&&status<=1;
}
int national_rewards_quote2918(R92P k,R92U era,R92U country,R92U kind,NationalRewardQuote2918*out,R92P b){
 if(!out)return 0;for(unsigned i=0;i<sizeof(*out)/sizeof(unsigned);i++)((unsigned*)out)[i]=0;
 k=clean(k);const NRContext2918*c=context(era,country);if(!k||!c||kind>1||(kind&&era!=19))return 0;
 const FactionProfile2913*f=faction_profile2913(era,country);if(!f||f->id!=c->profile)return 0;
 unsigned id=kind?NR_LAST2918:86100+c->profile;const NRDefinition2918*d=definition(id);
 out->id=id;out->profile=c->profile;out->era=era;out->country=country;out->row=c->row;out->gold=d->gold;out->item=d->item;out->count=d->count;
 R92P db=ptr(k,0x168);if(!db){out->state=NR_INVALID2918;return 1;}
 R92P cfg=clean(((R92P(*)(R92P,unsigned,unsigned))(b+0x19eb5c))(db,era,country));
 if(!cfg||integer(cfg,0)!=(int)c->row||(unsigned)(integer(cfg,0x14)+1)<2){out->state=NR_INVALID2918;return 1;}
 R92P a=manager(k,"Achievement",b),r=record(a,id);
 if(!record_valid(r,id,d)){out->state=NR_INVALID2918;return 1;}
 /* Pending belongs to this HQ instance. Loading a different profile creates
  * a new manager or replaces the row; an absent claim must not be fabricated. */
 NationalRewardsState2918*s=state(b);
 if(s->busy){out->state=NR_BUSY2918;return 1;}
 if(s->pending&&s->kernel==k&&s->manager==a&&s->row==record(a,s->id)&&integer(s->row,0xc)==-1){out->state=s->id==id?NR_PENDING2918:NR_BUSY2918;return 1;}
 if(integer(r,0xc)==-1){out->state=NR_CLAIMED2918;return 1;}
 R92P stage=manager(k,"Stage",b);
 out->state=stage&&((int(*)(R92P,unsigned))(b+0x23786c))(stage,c->row)?NR_READY2918:NR_NOT_WON2918;
 return 1;
}
int national_rewards_claim2918(R92P k,R92U era,R92U country,R92U kind,R92P b){
 NationalRewardQuote2918 q;if(!national_rewards_quote2918(k,era,country,kind,&q,b))return NR_UNAVAILABLE2918;
 if(q.state!=NR_READY2918&&q.state!=NR_PENDING2918)return q.state;
 NationalRewardsState2918*s=state(b);if(s->busy)return NR_BUSY2918;
 k=clean(k);R92P a=manager(k,"Achievement",b),r=record(a,q.id);s->busy=1;
 if(q.state==NR_PENDING2918){int ok=equipment_checkpoint107(k,b);s->busy=0;if(ok)s->pending=0;return ok?NR_SAVED2918:NR_PENDING2918;}
 /* Snapshot before grant. On a failed first checkpoint no grant or claim state
  * changes, including count/visibility. Re-entry stays blocked throughout. */
 if(!equipment_checkpoint107(k,b)){s->busy=0;return NR_SAVE_FAILED2918;}
 if(!record_valid(r,q.id,definition(q.id))||integer(r,0xc)==-1){s->busy=0;return NR_INVALID2918;}
 int old_status=integer(r,0xc);R92P old_count=*(R92P*)(r+0x10);unsigned char old_visible=*(unsigned char*)(r+0x1c);
 *(R92P*)(r+0x10)=1;*(int*)(r+0xc)=1;*(unsigned char*)(r+0x1c)=1;
 /* This is the existing author+original grant/unlock chain, not a second
  * resource implementation. Return value is UnlockId (0 here), NOT success. */
 ((int(*)(R92P,unsigned))(b+0x16e9884))(a,q.id);
 if(integer(r,0xc)!=-1){*(int*)(r+0xc)=old_status;*(R92P*)(r+0x10)=old_count;*(unsigned char*)(r+0x1c)=old_visible;s->busy=0;return NR_GRANT_FAILED2918;}
 s->kernel=k;s->manager=a;s->row=r;s->id=q.id;s->pending=1;
 int ok=equipment_checkpoint107(k,b);s->busy=0;if(ok)s->pending=0;
 return ok?NR_SAVED2918:NR_PENDING2918;
}
