/* 11.14 direct-damage boundary. Keep upstream calculation, guard dispatch and
 * one HP write; the Lua contract may supply a flat part and multiplicative
 * factors only at a real committed primary/counter packet, never previews. */
#include "battle72.h"
#ifndef TTZL_HOST72
#include "history92.h"
#include "counter92.h"
#include "active92.h"
#endif
typedef unsigned __int128 Wide72;
#define B72_MAGIC 0x32374c4au
static Battle72 *state72(B72P base){return (void *)(base+B72_OFFSET);}
int battle_idle72(B72P base){
 Battle72 *s=state72(base);
 return !s->depth&&!s->source&&!s->target;
}
int battle_packet72(int damage,int flat,const int *percent,B72U count){
 if(damage<=0)return 0;
 if(count>B72_FACTORS||flat < -100000||flat>100000)return -1;
 long start=(long)damage+flat;if(start<=0)return 0;
 Wide72 n=(unsigned long)start,d=1;
 for(B72U i=0;i<count;i++){
  if(percent[i]<-100||percent[i]>100)return -1;
  n*=(unsigned)(100+percent[i]);d*=100;
 }
 if(n>=d*2147483647u)return 2147483647;
 /* Exact integer division, with no libc/compiler runtime and one rounding.
  * The quotient is bounded above; eight factors fit the 128-bit numerator. */
 B72U q=0;
 for(int bit=30;bit>=0;bit--){Wide72 v=d<<bit;if(n>=v){n-=v;q|=1u<<bit;}}
 return (int)q;
}
static int ready72(Battle72 *s){return s->magic==B72_MAGIC&&s->version==B72_VERSION&&s->greenbox;}
static BattleCell72 *cell72(BattleLedger72 *s,B72P key,int create){
 if(!key||key>0x1000000000000ul||s->count>B72_CELLS)return 0;
 for(B72U i=0;i<s->count;i++)if(s->cells[i].key==key)return s->cells+i;
 if(!create||s->count==B72_CELLS)return 0;
 BattleCell72 *c=s->cells+s->count++;c->key=key;c->value=0;c->reserved=0;return c;
}
int battle_control72(B72P a,B72U op,B72U value,B72P base){
 Battle72 *s=state72(base);
 if(op==72){
  a&=0x00fffffffffffffful;
  if(value!=B72_VERSION||a<65536||(a&4095)||*(B72U *)a!=0x464c457fu)return 0;
  if(*(B72U *)(a+0xc0358)!=0xf9401008u||*(B72U *)(a+0xc0374)!=0xa9be7bfdu||
     *(B72U *)(a+0xc1aa4)!=0xa9bd7bfdu||*(B72U *)(a+0xc1718)!=0xf9400809u||
     *(B72U *)(a+0xc2c60)!=0xd10143ffu||*(B72U *)(a+0xc0ff0)!=0xd100c3ffu)return 0;
  if(s->depth)return 0;
  s->magic=B72_MAGIC;s->version=B72_VERSION;s->greenbox=a;
  s->prepared=s->sealed=s->count=s->error=0;return B72_VERSION;
 }
 if(op==73)return ready72(s)?B72_VERSION:0;
 if(!ready72(s))return 0;
#ifndef TTZL_HOST72
 if(op==271){
  if(s->depth!=2||!s->source||a!=s->target||value!=s->serial||s->counterIncoming105||
     !active_counter_rule104(a,5,base)||!counter_accept104(a,s->source,s->serial,base))return 0;
  s->counterIncoming105=s->serial;return 1;
 }
 if(op==266){
  if(s->depth||!s->source||a!=s->target||value!=s->serial||s->counterAccepted104)return 0;
  if(active_counter_rule104(a,5,base)){
   if(s->counterIncoming105!=s->serial||!counter_bound104(a,s->source,s->serial,base))return 0;
  }else if(!counter_accept104(a,s->source,s->serial,base))return 0;
  s->counterAccepted104=s->serial;return 1;
 }
 if(op==267)return s->counterAccepted104==s->serial&&value==s->serial&&a==s->target&&
  counter_bound104(a,s->source,s->serial,base);
#endif
 if(op==74){
  if(s->depth||a!=s->serial||value)return 0;
  s->source=s->target=0;s->seen[0]=s->seen[1]=0;return 1;
 }
 if(op==94)return (int)s->ledger.next_uid;
 if(op==89){if(s->ledger.next_uid>=2147483646u)return 0;return ++s->ledger.next_uid;}
 if(op>=90&&op<=93){
  BattleCell72 *c=cell72(&s->ledger,a,op!=90);if(!c)return 0;
  if(op==90)return c->value;
  if((int)value<0)return 0;
  if(op==91){c->value=(int)value;return 1;}
  if(op==92){if((B72U)c->value>=value)return 0;return ++c->value;}
  return 1;
 }
 if(!ready72(s)||s->depth!=1)return 0;
 if(op==80){
  if(s->prepared||s->sealed||(int)value < -100000||(int)value>100000){s->error=1;return 0;}
  s->flat=(int)value;s->count=0;s->prepared=1;return 1;
 }
 if(op==81){
  if(!s->prepared||s->sealed||s->count>=B72_FACTORS||(int)value < -100||(int)value>100){s->error=1;return 0;}
  s->factors[s->count++]=(int)value;return 1;
 }
#ifndef TTZL_HOST72
 if(op==83){
  if(!s->prepared||s->sealed||s->error||s->packetPhase!=1||a!=s->target||value!=8||s->receiptToken||s->count>=B72_FACTORS){s->error=1;return 0;}
  if(active_counter_rule104(a,0,base)&&s->counterAccepted104!=s->serial){s->error=1;return 0;}
  s->receiptToken=counter_prepare92(a,s->source,s->serial,base);
  if(!s->receiptToken){s->error=1;return 0;}
  int percent=active_counter_rule104(a,3,base),flat=active_counter_rule104(a,4,base);
  if(percent)s->factors[s->count++]=percent;
  s->flat+=flat;return 1;
 }
#endif
 if(op==82){
  if(!s->prepared||s->error)return -1;
  if(!s->sealed){
   s->result=battle_packet72(s->damage,s->flat,s->factors,s->count);s->sealed=1;
#ifndef TTZL_HOST72
   if(s->receiptToken&&(s->result<0||!counter_seal92(s->target,s->receiptToken,s->damage,s->result,s->serial,base))){s->error=1;return -1;}
#endif
  }
  return s->result;
 }
 return 0;
}
void battle_clear72(B72P base){
 Battle72 *s=state72(base);BattleLedger72 *l=&s->ledger;
#ifndef TTZL_HOST72
 counter_abort92(s->receiptToken,base);
#endif
 s->receiptToken=s->packetPhase=0;
 s->source=s->target=0;s->seen[0]=s->seen[1]=0;s->serial=0;
 l->count=l->next_uid=l->reserved=0;l->revision=1;
 for(B72U i=0;i<B72_CELLS;i++){l->cells[i].key=0;l->cells[i].value=0;l->cells[i].reserved=0;}
}
void battle_restore72(B72P base,const BattleLedger72 *l){
 BattleLedger72 *out=&state72(base)->ledger;
 out->count=l->count;out->next_uid=l->next_uid;out->revision=1;out->reserved=0;
 for(B72U i=0;i<B72_CELLS;i++)out->cells[i]=l->cells[i];
}
#ifndef TTZL_HOST72
static long invoke72(Battle72 *s,const char *name,const B72P *args,int count,int *ok){
 B72P g=s->greenbox;void *L=*(void **)(g+0x2925c0);*ok=0;
 if(!L)return 0;
 int (*top)(void *)=(void *)(g+0xc0358);
 void (*settop)(void *,int)=(void *)(g+0xc0374);
 int (*global)(void *,const char *)=(void *)(g+0xc1aa4);
 void (*push)(void *,long)=(void *)(g+0xc1718);
 int (*pcall)(void *,int,int,int,long,void *)=(void *)(g+0xc2c60);
 long (*integer)(void *,int,int *)=(void *)(g+0xc0ff0);
 int saved=top(L);long result=0;
 if(global(L,name)==6){
  for(int i=0;i<count;i++)push(L,(long)args[i]);
  if(pcall(L,count,1,0,0,0)==0)result=integer(L,-1,ok);
 }
 settop(L,saved);return result;
}
/* Read-only diplomacy queries may run during the upstream capture action.
 * The call restores the original Lua stack, never starts a battle callback
 * or mutates the current damage candidate. */
long battle_readonly105(const char *name,const B72P *args,int count,int *ok,B72P base){
 Battle72 *s=state72(base);*ok=0;
 return ready72(s)&&count==2?invoke72(s,name,args,count,ok):0;
}
long battle_lua92(const char *name,const B72P *args,int count,int *ok,B72P base){
 Battle72 *s=state72(base);*ok=0;
 if(!ready72(s)||!battle_idle72(base)||count<0||count>5)return 0;
 return invoke72(s,name,args,count,ok);
}
void battle_begin72(B72P fight,B72P base){
 Battle72 *s=state72(base);if(!ready72(s)||s->depth||!fight)return;
 s->source=s->target=0;s->seen[0]=s->seen[1]=0;
 s->counterAccepted104=s->counterIncoming105=0;
 /* The upstream normal-battle branch resolves precisely these two map IDs.
  * Special/scripted attacks do not enter this modifier layer. */
 int from=*(int *)(fight+0x28),to=*(int *)(fight+0x2c);
 B72P map=*(B72P *)(fight+0x150);
 if(!map||from<0||to<0||from==to||*(B72U *)(fight+0x130))return;
 B72P (*area)(B72P,int)=(void *)(base+0x1b9948);
 B72P a=area(map,from),b=area(map,to);if(!a||!b)return;
 s->source=*(B72P *)(a+0x128);s->target=*(B72P *)(b+0x128);
 if(!s->source||!s->target||s->source==s->target){s->source=s->target=0;return;}
 history_attack92(s->source,base);
 s->serial=(s->serial%2147483646u)+1;s->depth=2;
 B72P args[4]={fight,s->source,s->target,s->serial};int ok;
 long accepted=invoke72(s,"EW6_JLBegin72",args,4,&ok);s->depth=0;
 if(!ok||accepted!=1){s->source=s->target=0;}
}
int battle_damage72(int damage,B72P sourceArea,B72P targetArea,B72U phase,B72P base){
 Battle72 *s=state72(base);
 if(!ready72(s)||s->depth||damage<0||phase>1||!sourceArea||!targetArea)return damage;
 B72P a=*(B72P *)(sourceArea+0x128),b=*(B72P *)(targetArea+0x128);
 if(!a||!b||a==b)return damage;
 if(a!=(phase?s->target:s->source)||b!=(phase?s->source:s->target))return damage;
 if(s->seen[phase])return damage==s->prior[phase]?s->final[phase]:damage;
 s->depth=1;s->prepared=s->sealed=s->count=s->error=0;s->damage=damage;s->flat=0;
 s->packetPhase=phase;s->receiptToken=0;
 B72P args[5]={a,b,(B72P)damage,phase,s->serial};int ok=0;
 long result=invoke72(s,"EW6_JLPacket72",args,5,&ok);
 int apply=ok&&s->prepared&&s->sealed&&!s->error&&s->result>=0&&result==s->result;
 if(s->receiptToken){
  if(apply&&!counter_commit92(a,b,s->receiptToken,s->serial,base))apply=0;
  counter_abort92(s->receiptToken,base);s->receiptToken=0;
 }
 int final=apply?s->result:damage;
 s->prior[phase]=damage;s->final[phase]=final;s->seen[phase]=1;
 s->depth=0;s->prepared=s->sealed=s->count=s->error=0;
 return final;
}
#endif
