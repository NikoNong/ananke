/* ArmySettings has two intentionally different indices: slot/country vectors
 * retain all rows, while the Id map keeps the last row. A normal purchase must
 * preserve the row offered by the country's slot selection. Explicit Id-based
 * script creation and the author's guarded E6 archive protocol keep their
 * historical meaning. No table, Id, save byte or global index is rewritten. */
#include "army_identity2918.h"
#include "native_layout72.h"
#define AI2918_MAGIC 0x41493218u
typedef struct {
 R92U magic,serial;
 ArmyIdentityActive2918 active;
} ArmyIdentityState2918;
_Static_assert(sizeof(ArmyIdentityState2918)<=0x1000,"army identity state window");
extern R92P army_identity_original2918(R92P,R92U);
extern const unsigned char entities_recruit_factory_return2918[];
static R92P clean2918(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr2918(R92P p,R92U off){return p?clean2918(*(R92P*)(clean2918(p)+off)):0;}
static R92U word2918(R92P p,R92U off){return *(R92U*)(clean2918(p)+off);}
static ArmyIdentityState2918 *state2918(R92P b){return (void*)(b+JL_ARMY_IDENTITY2918);}
__attribute__((used)) void army_identity_clear2918(R92P b){
 if(!b)return;
 ArmyIdentityState2918 *s=state2918(b);
 s->magic=AI2918_MAGIC;s->serial=0;s->active=(ArmyIdentityActive2918){0};
}
__attribute__((used)) int army_identity_idle2918(R92P b){
 if(!b)return 1;
 const ArmyIdentityState2918 *s=state2918(b);
 return s->magic!=AI2918_MAGIC||!s->active.token;
}
/* Exact original duplicate-Id slots; three byte-identical repeated rows
 * (82180/82181/82182) intentionally require no fix. Selection itself still
 * executes the original author wrapper, with its country and age rules. */
static int slots2918(R92U id,R92U out[2]){
 switch(id){
 case 6500:out[0]=15;out[1]=22;return 2;
 case 8321:out[0]=32;out[1]=33;return 2;
 case 37774:out[0]=27;out[1]=32;return 2;
 case 82232:out[0]=6;return 1;
 case 91127:out[0]=26;out[1]=30;return 2;
 case 100105:case 100110:case 100125:out[0]=5;out[1]=9;return 2;
 case 300080:out[0]=32;out[1]=33;return 2;
 default:return 0;
 }
}
__attribute__((used)) void army_identity_enter2918(ArmyIdentityScope2918 *scope,R92P country,R92U id,R92P b){
 if(!scope)return;
 *scope=(ArmyIdentityScope2918){0};
 if(!b)return;
 ArmyIdentityState2918 *s=state2918(b);
 if(s->magic!=AI2918_MAGIC)army_identity_clear2918(b);
 scope->previous=s->active;
 R92U token=++s->serial;if(!token)token=++s->serial;
 scope->token=token;s->active=(ArmyIdentityActive2918){.token=token};
 R92U slots[2];int count=slots2918(id,slots);
 country=clean2918(country);
 if(!count||country<65536||(country&7))return;
 R92P cfg=ptr2918(country,8);if(!cfg)return;
 R92U cid=word2918(cfg,0);if(!cid)return;
 R92P kernel=((R92P(*)(void))(b+0x1dcb3c))();
 R92P db=ptr2918(kernel,0x168);if(!db)return;
 R92P fallback=clean2918(army_identity_original2918(db,id));if(!fallback)return;
 R92P picked=0;
 for(int i=0;i<count;i++){
  R92P row=((R92P(*)(R92P,R92U,R92U,R92U))(b+0x19d264))(db,slots[i],cid,0);
  if(!row||word2918(row,0)!=id)continue;
  /* Ambiguous future table changes retain their explicit Id meaning until
   * their actual selection contract is known, instead of guessing a slot. */
  if(picked&&clean2918(picked)!=clean2918(row))return;
  picked=row; /* Preserve allocator pointer tags for original identity comparisons. */
 }
 if(!picked)return;
 s->active=(ArmyIdentityActive2918){db,country,cfg,picked,id,cid,token};
}
__attribute__((used)) void army_identity_leave2918(const ArmyIdentityScope2918 *scope,R92P b){
 if(!scope||!b||!scope->token)return;
 ArmyIdentityState2918 *s=state2918(b);
 if(s->magic==AI2918_MAGIC&&s->active.token==scope->token)s->active=scope->previous;
 else s->active=(ArmyIdentityActive2918){0};
}
static int permitted2918(R92P caller,R92P sp,R92P b){
 R92P off=clean2918(caller)-b;
 switch(off){
 case 0x1fc594:case 0x1c1332c: /* original quotation + author discount */
 case 0x201cb0:case 0x201d28: /* availability and affordability */
 case 0x203134:case 0x2035c0: /* normal purchase row and unit count */
  return 1;
 case 0x1f1170:
  /* Original factory prologue saved its return address at SP+0x38.
   * Only the normal recruitment adapter may borrow the transaction's row.
   * An explicit script/summon using the same Id within a callback may not. */
  return sp&&ptr2918(sp,0x38)==clean2918((R92P)entities_recruit_factory_return2918);
 default:return 0; /* Includes dc1500 writer, dc1700 reader and all scripts. */
 }
}
__attribute__((used)) R92P army_identity_lookup2918(R92P db,R92U id,R92P b,R92P caller,R92P sp){
 const ArmyIdentityState2918 *s=state2918(b);
 const ArmyIdentityActive2918 *a=&s->active;
 if(s->magic==AI2918_MAGIC&&a->token&&a->row&&a->database==clean2918(db)&&
    a->ident==id&&ptr2918(a->country,8)==a->country_config&&
    word2918(a->country_config,0)==a->country_id&&word2918(a->row,0)==id&&
    permitted2918(caller,sp,b))return a->row;
 return army_identity_original2918(db,id);
}
extern int army_identity_available_original2918(R92P,R92U,R92U,R92U);
__attribute__((used)) int army_identity_available2918(R92P country,R92U ident,R92U tile,R92U flag,R92P b,R92P caller){
 R92P off=clean2918(caller)-b;
 /* UI enable/confirm, AI normal buy, normal country purchase and the
  * author's ordinary recruitment gate are the complete observed callers. */
 if(off!=0x2b7eec&&off!=0x2b76b0&&off!=0x240f50&&off!=0x203120&&off!=0x6f040c0)
  return army_identity_available_original2918(country,ident,tile,flag);
 ArmyIdentityScope2918 scope;
 army_identity_enter2918(&scope,country,ident,b);
 int allowed=army_identity_available_original2918(country,ident,tile,flag);
 army_identity_leave2918(&scope,b);
 return allowed;
}
