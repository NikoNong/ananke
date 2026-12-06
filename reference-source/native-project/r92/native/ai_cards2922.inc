/* Original card flow only: no second per-turn caster or fabricated stock.
 * Card research, culture fees, building gates, timing, inventory and effects
 * remain native. This opt-in layer filters utility and bounds extra pacing.
 * It records consumption only at the original 225d2c -> 203d78 boundary. */
#pragma clang section text=".text147" rodata=".rodata147"
extern P ui_base50(void);
static P cards_world2922(P b){P k=game(b);return k?clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle")):0;}
static const Receipt92*cards_row2922(const ReceiptBank92*s,U e,U f){return receipts_lookup92(s,(ReceiptKey92){AI_CARDS2922_DOMAIN,e,e?1u:0u,f});}
static int cards_put2922(Receipts92*s,U e,U f,U lo,U hi){return receipts_command92(s,AI_CARDS2922_DOMAIN,162,f)==1&&receipts_command92(s,e,163,e?1:0)==1&&receipts_command92(s,lo,166,hi)==1;}
static P cards_def2922(U id,P b){P k=game(b),db=raw(k,0x168);if(id<1001||id>1009||!valid(db))return 0;P d=((P(*)(P,U))(b+0x19a7d8))(db,id);return valid(d)&&val(d,0)==id&&val(d,0x28)==id-1000&&valid(ptr(d,0x60))?d:0;}
static int cards_enemy2922(P c,P b){return owner(c)&&*(unsigned char*)(clean(c)+0x138)&&opponent2922_enabled(b)&&hostile(c,player(b),b);}
static void cards_pending_clear2922(Runtime*r){r->cardCountry=r->cardManager=r->cardWorld=0;r->cardId=r->cardTarget=r->cardStock=r->cardSeq=r->cardPeriod=0;r->busy=0;}
/* Save admission and the next planner observe cancellation/scene change.
 * No wall clock, disk polling or raw pointer is retained across a new world. */
static void cards_cleanup2922(P b){
 Runtime*r=rt(b);if(!r->cardId)return;
 P world=cards_world2922(b);
 if(world!=r->cardWorld||!world||!opponent2922_enabled(b)){cards_pending_clear2922(r);return;}
 if(!ptr(r->cardManager,0x28))cards_pending_clear2922(r);
}
static int cards_stocked2922(P c){for(U i=1;i<=9;i++)if(val(c,0x7c+i*4)>0&&val(c,0x7c+i*4)<65536)return 1;return 0;}
/* Snapshot a rotating set once per player's own turn. Fixed turn order must
 * not give the same earliest countries every global slot. Original country
 * order is used, with a moving start; the chosen owners are saved. */
static int cards_period2922(P c,P b){
 Receipts92*s=store(b);P p=player(b);U po=owner(p),period=turns_value92(&s->live,po,181);
 const Receipt92*g=cards_row2922(&s->live,0,1);if(!po||!period)return 0;
 if(g){if(g->lo!=po||g->hi>period)return 0;if(g->hi==period)return 1;}
 P w=cards_world2922(b),m=ptr(w,0x290),first=ptr(m,0x28),last=ptr(m,0x30);
 if(!valid(first)||last<first||(last-first)%8||last-first>8192)return 0;
 U eligible[1024],n=0;
 for(P at=first;at<last;at+=8){P other=raw(at,0);U own=owner(other);
  if(!own||!*(unsigned char*)(clean(other)+0x138)||!cards_stocked2922(other)||!hostile(other,p,b))continue;
  int duplicate=0;for(U i=0;i<n;i++)if(eligible[i]==own)duplicate=1;
  if(duplicate)return 0;eligible[n++]=own;
 }
 const Receipt92*peak=row(&s->live,0,0,1),*total=cards_row2922(&s->live,0,2);
 U slots=min(3,1+(peak?peak->lo:0)/2),chosen[3]={0};
 if(n){U begin=((period-1)%n)*slots%n;for(U i=0;i<slots&&i<n;i++)chosen[i]=eligible[(begin+i)%n];}
 if(s->live.count>R92_CAPACITY-RESERVE_ROWS-8||s->live.revision>R92_MAX-32||s->tokenSequence>R92_MAX-32)return 0;
 U token=start(s);return token&&finish(s,token,cards_put2922(s,0,1,po,period)&&cards_put2922(s,0,2,0,total?total->hi:0)&&
  cards_put2922(s,0,3,slots,AI_PLAYER2922_SCHEMA)&&cards_put2922(s,0,4,chosen[0],chosen[1])&&cards_put2922(s,0,5,chosen[2],0));
}
/* Both entrypoints freshly check cards_enemy2922 before reaching readiness.
 * Do not repeat that native/Lua query inside the same synchronous admission;
 * dispatch still checks it independently after the planner has returned. */
static int cards_ready2922(P c,P b,int create){
 Runtime*r=rt(b);Receipts92*s=store(b);cards_cleanup2922(b);
 if(r->busy||r->fault||s->loading||s->activeToken||!history_ready92(b)||undo_in_progress178(b))return 0;
 U own=owner(c),seq=(U)turns_native92(c,181,0,b);if(!seq||turns_native92(c,182,0,b)!=2)return 0;
 if(create&&!cards_period2922(c,b))return 0;
 const Receipt92*g=cards_row2922(&s->live,0,1),*used=cards_row2922(&s->live,0,2),*limit=cards_row2922(&s->live,0,3);
 const Receipt92*a=cards_row2922(&s->live,0,4),*z=cards_row2922(&s->live,0,5),*last=cards_row2922(&s->live,own,1),*attempt=cards_row2922(&s->live,own,2);
 if(!g||!used||!limit||!a||!z||g->lo!=owner(player(b))||g->hi!=turns_value92(&s->live,g->lo,181)||used->lo>=limit->lo||used->hi>=R92_MAX)return 0;
 if(a->lo!=own&&a->hi!=own&&z->lo!=own)return 0;
 if((last&&last->lo&&(seq<=last->lo||seq-last->lo<3))||(attempt&&attempt->lo>=seq))return 0;
 return 1;
}
static int cards_alive2922(P a){U hp=val(a,0x44),maximum=val(a,0x48);return valid(a)&&hp&&hp<=maximum&&maximum<=65535;}
static int cards_near_enemy2922(P area,P c,Relations2923*relations,P b){
 for(U i=0;i<6;i++){P next=ptr(area,0x20+i*8),a=ptr(next,0x128);
  if(cards_alive2922(a)&&hostile_cached2923(c,raw(a,0x28),relations,b)&&(!realism2918_enabled(b)||vision2918_visible(c,next,b)))return 1;}
 return 0;
}
static U cards_demand2922(const Unit*u,Relations2923*relations,P b){
 P a=clean(u->army);U demand=0;
 if(*(unsigned char*)(clean(a)+0x104))demand|=1u<<5; /* actual poison, not low HP */
 if(val(u->area,0x100)||val(a,0x90))demand|=1u<<3;
 if(!cards_near_enemy2922(u->area,u->country,relations,b))return demand;
 demand|=(1u<<1)|(1u<<2);
 if(valid(ptr(a,0x10))&&val(ptr(a,0x10),4)&&u->hp*100/u->max>=50)demand|=1u<<4;
 if(val(a,0x4c)>0&&!val(a,0x50))demand|=1u<<6;
 if(!val(a,0xb4)&&(int)val(a,0xc4)<0&&(!val(a,0x4c)||*(unsigned char*)(clean(a)+0xa4)))demand|=1u<<7;
 for(U i=0;i<6;i++){
  P area=ptr(u->area,0x20+i*8),body=ptr(ptr(area,0xe8),0xd8);
  if(cards_alive2922(body)&&hostile_cached2923(u->country,raw(body,0x28),relations,b)&&(!realism2918_enabled(b)||vision2918_visible(u->country,area,b)))demand|=1u;
 }
 return demand;
}
/* At most one original paid project, and none while any owned building
 * already develops a card. Native research progress and the resulting stock
 * are in World; there is no second timer, grant, or custom inventory. */
static void cards_develop2922(P c,U demand,P b){
 P head=clean(c)+0x50,node=ptr(c,0x58),sites[8]={0};U seen=0,count=0;
 while(node&&node!=head){
  if(!valid(node)||seen++>=65536)return;
  P area=raw(node,0x10),building=raw(area,0xe8);
  if(valid(area)&&ptr(area,0x120)==clean(c)&&ptr(area,0x1d0)==ptr(c,0x3e0)&&valid(building)){
   if(val(building,0xb4)>0)return;
   if(count<8&&((P(*)(P,U))(b+0x1fb2f0))(building,6))sites[count++]=area;
  }
  node=ptr(node,8);
 }
 if(node!=head||!count)return;
 /* Cure present status first, then help a real front. Stocked types are
  * skipped so cooldown does not cause piles of unused identical cards. */
 const U order[9]={1006,1004,1005,1002,1001,1003,1008,1007,1009};
 for(U i=0;i<9;i++){
  U id=order[i],kind=id-1000;if(!(demand&(1u<<(kind-1)))||val(c,0x7c+kind*4)||!cards_def2922(id,b))continue;
  for(U at=0;at<count;at++){
   int source=(int)val(sites[at],8);if(source<0||!((int(*)(P,U,int,int))(b+0x201dac))(c,id,source,1))continue;
   U culture=balance(c,2);P building=raw(sites[at],0xe8);
   int result=((int(*)(P,U,int))(b+0x2036b4))(c,id,source);
   if(result&&val(building,0xb0)==id&&val(building,0xb4)>0&&balance(c,2)<=culture){crownless_trace161(23,7,id);return;}
   if(balance(c,2)!=culture)rt(b)->fault=1;
   crownless_trace161(23,8,id);return;
  }
 }
}
static int cards_target_value2922(U id,P area,P c,Relations2923*relations,P b){
 P a=raw(area,0x128),building=raw(area,0xe8),garrison=raw(building,0xd8);U hp=val(a,0x44),maximum=val(a,0x48);
 int own=cards_alive2922(a)&&ptr(a,0x28)==clean(c);
 /* Only offensive cards need the target army/garrison's diplomacy. Cure,
  * cleansing and friendly buffs retain their own gates and near-enemy query. */
 int foe=0,castle=0;
 if(id<=1003||id==1009){
  foe=cards_alive2922(a)&&hostile_cached2923(c,raw(a,0x28),relations,b);
  if(id<=1003)castle=cards_alive2922(garrison)&&hostile_cached2923(c,raw(garrison,0x28),relations,b);
 }
 if(id==1001){
  int siege=foe&&((int(*)(P))(b+0x1f5bf8))(a);
  return siege||castle?50+(siege&&raw(a,0x30)?20:0):0;
 }
 if(id==1002)return foe||castle?(int)min(60,foe?hp:val(garrison,0x44))+(foe&&raw(a,0x30)?20:0):0;
 if(id==1003){P target=castle?garrison:foe?a:0;return target&&!((int(*)(P))(b+0x1f598c))(target)?60:0;}
 if(id==1004)return (ptr(area,0x120)==clean(c)||own)&&(val(area,0x100)||val(a,0x90))?90:0;
 if(!own)return id==1009&&foe&&!*(unsigned char*)(clean(a)+0x104)?40:0;
 if(id==1005)return valid(ptr(a,0x10))&&val(ptr(a,0x10),4)&&hp*100/maximum>=50&&cards_near_enemy2922(area,c,relations,b)?70:0;
 if(id==1006)return *(unsigned char*)(clean(a)+0x104)?100:0;
 if(val(a,0xb4)||(int)val(a,0xc4)>=0)return 0;
 if(id==1007)return val(a,0x4c)>0&&!val(a,0x50)&&cards_near_enemy2922(area,c,relations,b)?45:0;
 if(id==1008)return (!val(a,0x4c)||*(unsigned char*)(clean(a)+0xa4))&&cards_near_enemy2922(area,c,relations,b)?80:0;
 return 0;
}
/* The original target enumerator accounts for actual card range and effects.
 * Its output is inspected, never replaced. Any unseen affected cell or ally
 * in an offensive effect rejects the entire cast, including area plague. */
static int cards_value2922(P c,U id,int source,int target,P b){
 if(source<0||target<0)return 0;Relations2923 relationCache={0};Relations2923*relations=&relationCache;P d=cards_def2922(id,b),map=raw(c,0x3e0),manager=raw(c,0x3f0);
 if(!d||!valid(map)||!valid(manager)||ptr(manager,0x60)!=clean(map))return 0;
 P cm=raw(manager,0x68);if(!valid(cm)||clean(((P(*)(P))(b+0x1b74dc))(cm))!=clean(c))return 0;
 P from=clean(((P(*)(P,int))(b+0x1b9948))(map,source)),to=clean(((P(*)(P,int))(b+0x1b9948))(map,target));
 if(!valid(from)||!valid(to)||ptr(from,0x1d0)!=clean(map)||ptr(to,0x1d0)!=clean(map))return 0;
 if(ptr(from,0x120)!=clean(c)&&ptr(ptr(from,0x128),0x28)!=clean(c))return 0;
 if(realism2918_enabled(b)&&!vision2918_visible(c,to,b))return 0;
 P actor=ptr(from,0x128);if(actor&&realism2918_enabled(b)&&realism2918_supply(actor,b)==0)return 0;
 if(!((int(*)(P,U,int,int,int))(b+0x202384))(c,id,source,target,0))return 0;
 P vector[3]={0};((void(*)(P,U,int,P*))(b+0x226050))(manager,id,target,vector);
 P first=clean(vector[0]),last=clean(vector[1]);int score=0,ok=1;
 if(!first||last<first||(last-first)%4||last-first>127*4||clean(vector[2])<last)ok=0;
 if(ok)for(P at=first;at<last;at+=4){
  int tile=*(int*)at;P area=tile<0?0:clean(((P(*)(P,int))(b+0x1b9948))(map,tile));
  if(!valid(area)||ptr(area,0x1d0)!=clean(map)||(realism2918_enabled(b)&&!vision2918_visible(c,area,b))){ok=0;break;}
  if(id<=1003||id==1009){P a=ptr(area,0x128),body=ptr(ptr(area,0xe8),0xd8);
   if((cards_alive2922(a)&&!hostile_cached2923(c,raw(a,0x28),relations,b))||(cards_alive2922(body)&&!hostile_cached2923(c,raw(body,0x28),relations,b))){ok=0;break;}}
  score+=cards_target_value2922(id,area,c,relations,b);
 }
 if(vector[0])((void(*)(P))(b+0x159f50))(vector[0]);return ok?score:0;
}
__attribute__((used)) int ai_player_card_plan2922(P planner){
 P b=ui_base50();if(!opponent2922_enabled(b))return ((int(*)(P))(b+0x2425f0))(planner);
 P action=raw(planner,0x90);if(!action){P k=raw(planner,8);if(k)action=((P(*)(P,const char*))(b+0x1dd674))(k,"ActionAI");}
 P c=raw(action,0x28);if(!cards_enemy2922(c,b))return ((int(*)(P))(b+0x2425f0))(planner);
 if(!cards_ready2922(c,b,1))return 0;
 if(realism2918_enabled(b))vision2918_invalidate_observer(c,b);
 int native=((int(*)(P))(b+0x2425f0))(planner);
 U original=native?val(planner,0x4c):0;
 if(native&&cards_value2922(c,original,(int)val(planner,0x50),(int)val(planner,0x54),b)>0)return 1;
 /* Bound extra original target searches to two; do not turn one AI update
  * into nine whole-map scans. Rotation prevents a permanent first-type bias. */
 U seq=(U)turns_native92(c,181,0,b),tries=0;
 for(U n=0;n<9&&tries<2;n++){
  U id=1001+(seq+owner(c)+n)%9;if(id==original||!val(c,0x7c+(id-1000)*4))continue;
  P def=cards_def2922(id,b);if(!def)continue;int source=-1,target=-1;tries++;
  if(!((int(*)(P,P,P,int*,int*))(b+0x23fbd8))(planner,c,def,&source,&target)||cards_value2922(c,id,source,target,b)<=0)continue;
  *(U*)(clean(planner)+0x4c)=id;*(int*)(clean(planner)+0x50)=source;*(int*)(clean(planner)+0x54)=target;
  *(P*)(clean(planner)+0x58)=*(P*)(b+0x6eb818);return 1;
 }
 return 0;
}
/* Stock Country::PlayCard reports success after calling the dispatcher,
 * regardless of its return value. A rejected custom cast therefore must
 * perform the stock invalid-command cancellation; otherwise Country+154
 * remains pending without an animation that could deliver completion.
 * Never cancel an existing native card animation or consume stock here. */
static int cards_reject2924(P manager,P c,P b){
 if(valid(c)&&valid(manager)&&!raw(manager,0x28))
  ((void(*)(P))(b+0x203c0c))(c);
 return 0;
}
__attribute__((used)) int ai_player_card_dispatch2922(P manager,U id,int source,int target,int free_card,int instant){
 P b=ui_base50();if(free_card||!opponent2922_enabled(b))return ((int(*)(P,U,int,int,int,int))(b+0x225d54))(manager,id,source,target,free_card,instant);
 P cm=raw(manager,0x68),c=cm?((P(*)(P))(b+0x1b74dc))(cm):0;
 /* Scripted free effects are not ordinary AI inventory actions. The normal
  * planner always passes free=0; its legal check never bypasses inventory. */
 if(free_card||!cards_enemy2922(c,b))return ((int(*)(P,U,int,int,int,int))(b+0x225d54))(manager,id,source,target,free_card,instant);
 if(!cards_ready2922(c,b,0)||cards_value2922(c,id,source,target,b)<=0)return cards_reject2924(manager,c,b);
 Receipts92*s=store(b);Runtime*r=rt(b);U own=owner(c),seq=(U)turns_native92(c,181,0,b);
 const Receipt92*g=cards_row2922(&s->live,0,1),*last=cards_row2922(&s->live,own,1);
 U stock=val(c,0x7c+(id-1000)*4);if(!stock||stock>65535||!g||s->live.count>R92_CAPACITY-RESERVE_ROWS-3||s->live.revision>R92_MAX-32||s->tokenSequence>R92_MAX-32)return cards_reject2924(manager,c,b);
 U period=g->hi,token=start(s);if(!token||!finish(s,token,cards_put2922(s,own,1,last?last->lo:0,last?last->hi:0)&&
    cards_put2922(s,own,2,seq,id)&&cards_put2922(s,own,3,(U)target+1,AI_PLAYER2922_SCHEMA)))return cards_reject2924(manager,c,b);
 r->busy=1;r->cardCountry=clean(c);r->cardManager=clean(manager);r->cardWorld=cards_world2922(b);
 r->cardId=id;r->cardTarget=(U)target;r->cardStock=stock;r->cardSeq=seq;r->cardPeriod=period;
 undo_irreversible178(b,34);
 int result=((int(*)(P,U,int,int,int,int))(b+0x225d54))(manager,id,source,target,0,instant);
 if(!result){if(r->cardId)cards_pending_clear2922(r);return cards_reject2924(manager,c,b);}
 return result;
}
__attribute__((used)) void ai_player_card_consume2922(P c,U id,int target,int free_card){
 P b=ui_base50();Runtime*r=rt(b);int ours=r->cardId&&r->cardCountry==clean(c)&&r->cardId==id&&r->cardTarget==(U)target&&!free_card;
 ((void(*)(P,U,int,int))(b+0x203d78))(c,id,target,free_card);
 if(!ours)return;
 U after=val(c,0x7c+(id-1000)*4);
 if(after==r->cardStock){crownless_trace161(23,6,id);cards_pending_clear2922(r);return;}
 if(after+1!=r->cardStock){r->fault=1;cards_pending_clear2922(r);return;}
 Receipts92*s=store(b);U own=owner(c);
 const Receipt92*g=cards_row2922(&s->live,0,1),*sum=cards_row2922(&s->live,0,2),*last=cards_row2922(&s->live,own,1);
 if(!g||!sum||!last||g->hi!=r->cardPeriod||sum->lo>=3||sum->hi>=R92_MAX||last->hi>=R92_MAX){r->fault=1;cards_pending_clear2922(r);return;}
 U token=start(s);if(!token||!finish(s,token,cards_put2922(s,0,2,sum->lo+1,sum->hi+1)&&cards_put2922(s,own,1,r->cardSeq,last->hi+1)))r->fault=1;
 crownless_trace161(23,5,id);cards_pending_clear2922(r);
}
static int cards_valid2922(const ReceiptBank92*s){
 U found=0,total=0,optin=0;const Receipt92*g=cards_row2922(s,0,1),*sum=cards_row2922(s,0,2),*limit=cards_row2922(s,0,3),*a=cards_row2922(s,0,4),*z=cards_row2922(s,0,5);
 for(U i=0;i<s->count;i++){
  const Receipt92*q=s->rows+i;if(q->key.domain==OPPONENT2922_DOMAIN&&q->key.entity==2&&q->lo==1&&q->hi==AI_PLAYER2922_SCHEMA)optin++;
  if(q->key.domain!=AI_CARDS2922_DOMAIN)continue;found++;
  if(receipts_lookup92(s,q->key)!=q)return 0;U e=q->key.entity,f=q->key.field;
  if(!e){if(q->key.subject||f<1||f>5)return 0;}
  else {
   const Receipt92*l=cards_row2922(s,e,1),*t=cards_row2922(s,e,2),*v=cards_row2922(s,e,3);
   if(e>1048576||q->key.subject!=1||f<1||f>3||!l||!t||!v||l->lo>t->lo||!t->lo||t->lo>turns_value92(s,e,181)||t->hi<1001||t->hi>1009||!v->lo||v->hi!=AI_PLAYER2922_SCHEMA||(!l->lo!=!l->hi))return 0;
   if(f==1){if(total>R92_MAX-l->hi)return 0;total+=l->hi;}
  }
 }
 if(!found)return 1;
 if(optin!=1||!g||!sum||!limit||!a||!z||!g->lo||g->lo>1048576||!g->hi||g->hi>turns_value92(s,g->lo,181)||!limit->lo||limit->lo>3||limit->hi!=AI_PLAYER2922_SCHEMA||sum->lo>limit->lo||sum->hi!=total||sum->lo>total||a->lo>1048576||a->hi>1048576||z->lo>1048576||z->hi)return 0;
 if((a->lo&&a->lo==a->hi)||(z->lo&&(z->lo==a->lo||z->lo==a->hi)))return 0;
 if((limit->lo<3&&z->lo)||(limit->lo<2&&a->hi))return 0;return 1;
}
#pragma clang section text=".text2913" rodata=".rodata2913"
