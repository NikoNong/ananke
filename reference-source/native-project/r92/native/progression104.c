/* One-way, per-record title schema. Experience, equipment, learned skills,
 * military rank and unrelated protobuf extensions are never rewritten. */
#include "progression104.h"
#include "progression_data104.h"
#include "native_layout72.h"
static R92P clean104(R92P p){return p&0x00fffffffffffffful;}
static R92P pointer104(R92P p,R92U off){return clean104(*(R92P *)(p+off));}
int progression_bank104(const ReceiptBank92 *bank){
 int found=0;
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;if(r->key.domain!=P104_WORLD_DOMAIN)continue;
  if(found||r->key.entity||r->key.subject||r->key.field!=1||r->lo!=P104_SCHEMA||r->hi)return -1;
  found=1;
 }
 return found;
}
int progression_snapshot104(R92P b){
 if(!P104_ENABLED)return 0;
 Receipts92 *s=(void *)(b+JL_RECEIPTS92);
 if(receipts_command92(s,R92_VERSION,160,0)!=R92_VERSION||s->loading||s->activeToken)return 0;
 int present=progression_bank104(&s->live);if(present)return present==1;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 int ok=receipts_command92(s,P104_WORLD_DOMAIN,162,1)==1&&receipts_command92(s,0,163,0)==1&&
  receipts_command92(s,P104_SCHEMA,166,0)==1;
 if(!ok){receipts_command92(s,token,169,0);return 0;}
 return receipts_command92(s,token,168,0)==1;
}
__attribute__((used)) int progression_schema104(R92P proto){
 proto=clean104(proto);if(proto<65536||(proto&7))return 2;
 R92P vec=pointer104(proto,8);if(!vec)return 0;
 R92P first=pointer104(vec,0),last=pointer104(vec,8),cap=pointer104(vec,16);
 if(!first)return last||cap?2:0;
 if((first&7)||last<first||cap<last||(last-first)%16||last-first>1048576)return 2;
 int found=0;
 for(R92P p=first;p<last;p+=16){
  R92U tag=*(R92U *)p;
  if((tag&0x1fffffffu)!=P104_FIELD)continue;
  if(found||(tag>>29)||*(R92P *)(p+8)!=P104_SCHEMA)return 2;
  found=1;
 }
 return found;
}
__attribute__((used)) int progression_limit104(R92P cfg){
 cfg=clean104(cfg);if(cfg<65536||(cfg&7))return 0;
 R92P first=pointer104(cfg,0x18d0),last=pointer104(cfg,0x18d8),cap=pointer104(cfg,0x18e0);
 if(!first||(first&7)||last<first||cap<last||(last-first)%8||last-first>131072)return 0;
 int maximum=0;
 for(R92P p=first;p<last;p+=8){
  R92P row=pointer104(p,0);if(!row)continue;
  int level=*(int *)row;
  if(*(R92U *)(row+0xac)==0&&level>maximum&&level<=40)maximum=level;
 }
 return maximum;
}
__attribute__((used)) int progression_read104(R92P general,R92P proto,R92P b){
 general=clean104(general);proto=clean104(proto);
 if(general<65536||(general&7))return 0;
 int schema=progression_schema104(proto);if(schema==2)return 0;
 int level=*(int *)(proto+0x28),next=level;
 if(!schema){
  next=level<1?1:level<=30?progression_map104[level]:40;
 }else if(level<1||level>40)return 0;
 R92P game=clean104(((R92P (*)(void))(b+0x1dcb3c))());
 R92P cfg=game?pointer104(game,0x168):0;if(!cfg)return 0;
 R92P row=clean104(((R92P (*)(R92P,int,R92P))(b+0x1c6380))(cfg,next,general));
 if(!row||*(int *)row!=next||*(R92U *)(row+0xac)!=0)return 0;
 *(R92P *)(general+0x88)=row;
 return 1;
}
/* World records contain their own title byte, separate from HQ protobuf.
 * Managed HQ generals have already migrated at the manager boundary; only
 * independent world generals translate the old byte. The per-unit schema is
 * serialized by the author's existing unit TempVar archive. */
__attribute__((used)) int progression_unit104(R92P army,R92U schema,R92P b){
 if(!P104_ENABLED||!((Receipts92 *)(b+JL_RECEIPTS92))->loading)return 0;
 if(schema&&schema!=P104_SCHEMA)return 0;
 /* A missing unit marker in a current world is corruption, not permission
  * to translate an already-current title for a second time. */
 const Receipt92 *world=receipts_lookup92(&((Receipts92 *)(b+JL_RECEIPTS92))->pending,
  (ReceiptKey92){P104_WORLD_DOMAIN,0,0,1});
 if(world&&schema!=P104_SCHEMA)return 0;
 army=clean104(army);if(army<65536||(army&7))return 0;
 R92P g=pointer104(army,0x30);if(!g)return 1;
 if(pointer104(g,0xd0)!=army||!pointer104(g,0x78))return 0;
 R92P title=pointer104(g,0x88);if(!title)return 0;
 int level=*(int *)title;
 if(schema||pointer104(g,0xc8))return level>=1&&level<=40;
 int next=level<1?1:level<=30?progression_map104[level]:40;
 R92P game=clean104(((R92P (*)(void))(b+0x1dcb3c))());
 R92P cfg=game?pointer104(game,0x168):0;if(!cfg)return 0;
 R92P row=clean104(((R92P (*)(R92P,int,R92P))(b+0x1c6380))(cfg,next,g));
 if(!row||*(int *)row!=next||*(R92U *)(row+0xac)!=0)return 0;
 *(R92P *)(g+0x88)=row;return 1;
}
__attribute__((used)) int progression_write104(R92P proto,int invalid,R92P b){
 int prior=progression_schema104(proto);
 if(prior)return !invalid&&prior==1;
 ((void (*)(R92P,int,R92P))(b+0x66aa84))(clean104(proto)+8,P104_FIELD,invalid?0:P104_SCHEMA);
 return !invalid;
}
