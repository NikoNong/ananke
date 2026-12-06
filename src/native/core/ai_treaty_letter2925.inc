/* A pending letter belongs to this saved world and human polity. It occupies
 * one reusable receipt row. Native inbox traffic always has priority. */
#define AI_LETTER_DOMAIN2925 92051u
#define AI_LETTER_LIFETIME2925 5u
enum { AIL_PENDING=1, AIL_LATER=2, AIL_ACCEPTED=3, AIL_DECLINED=4 };
typedef struct { U era,human,round,sender,action,status,fee,enemy; } Letter2925;
int rep_unified_live2934(P);
int rep_war_notice_open124(P,P,P);
int rep_war_request_valid2934(P,U,U,U,P);
int rep_war_request_reply2934(P,U,U,U,P);
typedef struct { P scene,form,world;Letter2925 letter; } LetterView2925;
extern P ui_base50(void);
extern P create_menu_widget(P,P,const char*,unsigned,const char*);
extern unsigned append92(char*,unsigned,unsigned,const char*);
extern unsigned number92(char*,unsigned,unsigned,unsigned);
extern void kb2912_contain_rect(const float*,float*);
static P form_child(P p,const char *id,P b){return p?((P(*)(P,const char*))(b+0x2e51c4))(p,id):0;}
static void form_show(P p,int show,P b){if(p)((void(*)(P,int))(b+0x2e5740))(p,show);}
static LetterView2925*letter_view(P b){return (LetterView2925*)(b+JL_OPPONENT2922+64);}
static U encode_letter(const Letter2925*l){return l->sender|(l->action<<10)|(l->status<<12)|(l->fee<<15);}
static ReceiptKey92 letter_key(U era,U human){return (ReceiptKey92){AI_LETTER_DOMAIN2925,era,human,1};}
static int read_letter(P b,U era,U human,Letter2925*l){
 Receipts92 *s=(Receipts92*)(b+JL_RECEIPTS92);
 const Receipt92*r=receipts_lookup92(&s->live,letter_key(era,human));
 if(!r||!r->lo)return 0;
 U x=r->hi;*l=(Letter2925){era,human,r->lo,x&1023,(x>>10)&3,(x>>12)&7,x>>15};
 if(!l->action){ReceiptKey92 k=letter_key(era,human);k.field=2;
  const Receipt92*enemy=receipts_lookup92(&s->live,k);l->enemy=enemy?enemy->lo:0;}
 return l->sender&&l->sender!=human&&l->action<=3&&l->status>=AIL_PENDING&&
        l->status<=AIL_DECLINED&&l->fee<=65535&&
        (l->action?(l->fee>0||rep_unified_live2934(b)):l->enemy>0&&l->enemy<1024&&l->enemy!=human&&l->enemy!=l->sender);
}

static int publish_letter(P b,const Letter2925*l){
 Receipts92*s=(Receipts92*)(b+JL_RECEIPTS92);ReceiptKey92 k=letter_key(l->era,l->human);
 U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 int staged=receipts_command92(s,k.domain,162,k.field)&&receipts_command92(s,k.entity,163,k.subject)&&
            receipts_command92(s,l->round,166,encode_letter(l));
 k.field=2;
 staged=staged&&receipts_command92(s,k.domain,162,k.field)&&receipts_command92(s,k.entity,163,k.subject)&&
            receipts_command92(s,l->enemy,166,0);
 if(!staged){receipts_command92(s,token,169,0);return 0;}
 return receipts_command92(s,token,168,0)==1;
}

static int prepare_quote(P state,U a,U receiver,U action,U fee,U quote[14],P b){
 if ((action==2||action==3)&&!rep_can_offer(state,a,receiver,action==3?4:5,b))return 0;
 return ((int(*)(P,U,U,U,U,U*,U))(b+0x203a108))(state,a,receiver,action,fee,quote,0)==0&&
        quote[7]==fee&&quote[8]>0&&quote[8]<=100&&quote[11]==action;
}
static int send_letter(P state,P sponsor,U sender,U human,U round,U action,P b){
 if(round>R92_MAX-9)return 0;
 U era=value(state,12);Letter2925 previous;
 if(read_letter(b,era,human,&previous)&&(round<previous.round||round-previous.round<9))return 0;
 P pair=bilateral(state,sender,human,b);if(!pair)return 0;
 U relation=value(pair,20),flags=value(pair,24);
 if(relation==3)return rep_ai_contract(state,sender,human,round,b);
 if(action<1||action>3||relation>2||!(flags&4))return 0;
 U fee=rep_unified_live2934(b)?0:era_fee(state,action,b),quote[14];
 if((!fee&&!rep_unified_live2934(b))||fee>65535||!prepare_quote(state,sender,human,action,fee,quote,b))return 0;
 int purse=((int(*)(P,U))(b+0x205a0b8))(sponsor,0);
 if(purse<0||(U)purse<fee)return 0;
 Letter2925 l={era,human,round,sender,action,AIL_PENDING,fee};
 if(!publish_letter(b,&l))return 0;
 ((void(*)(P,int))(b+0x1fcee0))(sponsor,purse-(int)fee);
 return 1;
}

static int player_letter(P k,P b,Letter2925*l,P*world){
 if(!k)return 0;
 P w=ptr(b,0x37c3ad0),state=b+0x39ffa50;
 if(!valid(w)||ptr(w,8)!=clean(k)||value(w,0x1f4)!=2||value(state,0)!=0x31445045||
    value(state,8)!=1||value(state,12)!=value(w,0x1f8))return 0;
 P m=raw(w,0x290);if(!valid(m))return 0;
 P player=((P(*)(P))(b+0x1b7578))(m);
 if(!valid(player)||clean(((P(*)(P))(b+0x1b74dc))(m))!=clean(player))return 0;
 U id=value(ptr(player,8),0),round=value(state,32),n=value(state,24);
 if(!id||id>=1024||!n||n>256||!read_letter(b,value(state,12),id,l)||
    (l->status!=AIL_PENDING&&l->status!=AIL_LATER)||round<l->round||round-l->round>AI_LETTER_LIFETIME2925)return 0;
 U sender=0,receiver=0;
 for(U i=0;i<n;i++){
  P r=state+0x24+28*i;U cid=value(r,0);
  if(cid==l->sender&&independent(state,i))sender++;
  if(cid==id&&value(r,4)==id&&value(r,20)==1&&value(r,24)==1)receiver++;
 }
 P pair=bilateral(state,l->sender,id,b);
 if(sender!=1||receiver!=1||!pair)return 0;
 if(!l->action){if(!rep_war_request_valid2934(state,id,l->sender,l->enemy,b))return 0;}
 else{U grade=value(pair,20);if(!(value(pair,24)&4)||(value(pair,24)&8)||
  (l->action==1?grade!=0:l->action==2?grade!=1:grade!=1&&grade!=2))return 0;}
 if(world)*world=w;return 1;
}

/* Choice is explicit, so acceptance uses the stock apply path with a consenting
 * recipient. The embassy charge was paid exactly once when the letter was sent. */
__attribute__((used)) int ai_treaty_letter_reply2925(P k,U sent,U issuer,U choice,P b){
 Letter2925 l;
 if(choice>2||!player_letter(k,b,&l,0)||l.round!=sent||l.sender!=issuer)return 0;
 if(choice==2){
  if(l.status==AIL_LATER)return 1;l.status=AIL_LATER;return publish_letter(b,&l);
 }
 if(!l.action){
  int result=rep_war_request_reply2934(b+0x39ffa50,l.sender,l.enemy,choice,b);
  if(!result)return 0;l.status=choice?AIL_ACCEPTED:AIL_DECLINED;return publish_letter(b,&l);
 }
 if(!choice){l.status=AIL_DECLINED;return publish_letter(b,&l);}
 P state=b+0x39ffa50;U quote[14];
 if(!prepare_quote(state,l.sender,l.human,l.action,l.fee,quote,b))return 0;
 int escrow=(int)l.fee;
 if(((int(*)(P,U*,U,int*,U))(b+0x203a7cc))(state,quote,0,&escrow,0)!=1||escrow!=0)return 0;
 /* The consented state transition itself makes this letter ineligible.
  * Never consume the pending letter before a treaty can actually commit. */
 l.status=AIL_ACCEPTED;publish_letter(b,&l);return 1;
}

static const char letter_layout[]=
 "<GroupBox id='ai2925_letter' visible='false' z='201'><Button id='ai2925_block'/>"
 "<Image id='ai2925_paper' image='back_groud_tip.png' drawmode='extend' halign='left' valign='top'>"
 "<Label id='ai2925_subject' font='font_text_2' htextalign='center' vtextalign='center' color='#F7D890'/>"
 "<Label id='ai2925_body' font='font_text_3' breakwords='true' htextalign='center' vtextalign='center' color='#FAEFD6'/>"
 "<Button id='ai2925_yes' normalimage='genbtn2.png' drawmode='extend'><Label id='ai2925_yes_text' font='font_text_3' htextalign='center' vtextalign='center'/></Button>"
 "<Button id='ai2925_no' normalimage='genbtn2.png' drawmode='extend'><Label id='ai2925_no_text' font='font_text_3' htextalign='center' vtextalign='center'/></Button>"
 "<Button id='ai2925_later' normalimage='genbtn2.png' drawmode='extend'><Label id='ai2925_later_text' font='font_text_3' htextalign='center' vtextalign='center'/></Button>"
 "</Image></GroupBox>";
static void letter_click(P k,P e,P scene){
 P b=ui_base50();LetterView2925*v=letter_view(b);
 P form=raw(scene,0x60),live=0;Letter2925 now;
 if(!valid(form)||v->scene!=scene||v->form!=form||ptr(scene,8)!=clean(k))return;
 U choice=e==form_child(form,"ai2925_yes",b)?1:e==form_child(form,"ai2925_no",b)?0:
          e==form_child(form,"ai2925_later",b)?2:3;
 if(choice>2)return;
 if(player_letter(k,b,&now,&live)&&v->world==live&&now.human==v->letter.human&&now.era==v->letter.era&&
    now.action==v->letter.action)ai_treaty_letter_reply2925(k,v->letter.round,v->letter.sender,choice,b);
 form_show(form_child(form,"ai2925_letter",b),0,b);v->scene=0;
}
static void letter_block(P k,P e,P scene){(void)k;(void)e;(void)scene;}
static void letter_label(P f,const char*id,const char*s,P b){
 P p=form_child(f,id,b);if(p)((void(*)(P,const char*))(b+0x2eb5b4))(p,s);
}
static void letter_rect(P p,float x,float y,float w,float h,P b){
 if(p){float margin[4]={x,y,0,0};((void(*)(P,const float*))(b+0x2e4e64))(p,margin);
  ((void(*)(P,float,float))(b+0x2e5ce8))(p,w,h);}
}
static void letter_fit(P f,P k,P b){
 float width=(float)value(k,0x58),height=(float)value(k,0x5c),density=*(float*)(clean(k)+0x9c);
 if(!(density>0&&density<12))density=1;
 float in[8]={width,height,0,0,0,0,800,364},rect[5];
 for(U i=0;i<4;i++){float v=*(float*)(clean(k)+0x70+4*i);in[2+i]=v>=0&&v<2048?v:0;}
 kb2912_contain_rect(in,rect);
 float q=rect[4]/density;
 letter_rect(form_child(f,"ai2925_paper",b),rect[0]/density,rect[1]/density,rect[2]/density,rect[3]/density,b);
 static const struct {const char*id;float x,y,w,h;} layout[]={
  {"ai2925_subject",32,27,736,53},{"ai2925_body",48,90,704,160},
  {"ai2925_yes",37,268,227,66},{"ai2925_no",286,268,227,66},{"ai2925_later",535,268,227,66}};
 for(U i=0;i<sizeof(layout)/sizeof(*layout);i++)letter_rect(form_child(f,layout[i].id,b),
  layout[i].x*q,layout[i].y*q,layout[i].w*q,layout[i].h*q,b);
}
static int letter_open(P k,P scene,U automatic,P b){
 Letter2925 l;P w;
 if(!valid(scene)||ptr(scene,8)!=clean(k)||!player_letter(k,b,&l,&w)||(automatic&&l.status==AIL_LATER))return 0;
 /* Keep genuine dilemmas and native AI letters ahead of this invitation. */
 U mail[10];
 if(((int(*)(P,U*))(b+0x20208b8))(k,mail)==1||
    (!rep_unified_live2934(b)&&((int(*)(P,U*))(b+0x204fe08))(k,mail)==1))return 0;
 P f=raw(scene,0x60);if(!valid(f))return 0;
 P panel=form_child(f,"ai2925_letter",b);
 if(!panel)panel=create_menu_widget(f,b,letter_layout,sizeof(letter_layout),"GroupBox");
 if(!panel)return 0;
 LetterView2925*v=letter_view(b);
 if(v->scene==scene&&v->form==f&&v->world==w&&v->letter.human==l.human&&
    v->letter.round==l.round&&v->letter.sender==l.sender&&*(unsigned char*)(clean(panel)+0x154)){
  letter_fit(f,k,b);return 1;
 }
 int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 char key[40],body[512];U n=append92(key,0,sizeof(key),"country_");number92(key,n,sizeof(key),l.sender);
 const char *name=((const char*(*)(P,const char*))(b+0x1de71c))(k,key);
 if(!name||!*name||name==key||(*name=='c'&&name[1]=='o'&&name[2]=='u'&&name[3]=='n'))name=en?"A neighbouring country":"邻国";
 n=append92(body,0,sizeof(body),name);n=append92(body,n,sizeof(body),en?
   (l.action==0?" calls on your alliance to join its current war.":l.action==3?" invites you to form a military alliance.":l.action==1?" offers to end the war and sign peace.":" requests a mutual passage agreement."):
   (l.action==0?"请求履行同盟义务，加入其正在进行的战争。":l.action==3?"派使者前来，希望两国结为同盟。":l.action==1?"派使者前来，希望两国结束战争、签署和平协议。":"派使者前来，希望两国签署通行协定。"));
 if(!l.action){
  n=append92(body,n,sizeof(body),en?" Enemy: ":" 敌国：");
  U at=append92(key,0,sizeof(key),"country_");number92(key,at,sizeof(key),l.enemy);
  const char*enemy=((const char*(*)(P,const char*))(b+0x1de71c))(k,key);
  n=append92(body,n,sizeof(body),enemy&&*enemy?enemy:key);
  n=append92(body,n,sizeof(body),en?". Declining costs 5 reputation. Reply by round ":"。拒绝扣除5点信誉。请在第 ");
 }else n=append92(body,n,sizeof(body),rep_unified_live2934(b)?(en?"\nThe current-state treaty policy applies. Please reply by round ":"\n按当前局势评估条约。请在第 "):(en?"\nIts treasury has paid the embassy fee. Your decision is due by round ":"\n使节费用已由对方支付。请在第 "));
 n=number92(body,n,sizeof(body),l.round+AI_LETTER_LIFETIME2925);append92(body,n,sizeof(body),en?".":" 回合结束前答复。");
 letter_label(f,"ai2925_subject",en?"Diplomatic letter":"外交来函",b);letter_label(f,"ai2925_body",body,b);
 letter_label(f,"ai2925_yes_text",en?"Accept":"同意签署",b);letter_label(f,"ai2925_no_text",en?"Decline":"谢绝",b);
 letter_label(f,"ai2925_later_text",en?"Decide later":"稍后答复",b);
 void(*bind)(P,int,const char*,void(*)(P,P,P))=(void*)(b+0x1e5ba0);
 bind(scene,0,"ai2925_block",letter_block);bind(scene,0,"ai2925_yes",letter_click);
 bind(scene,0,"ai2925_no",letter_click);bind(scene,0,"ai2925_later",letter_click);
 *letter_view(b)=(LetterView2925){scene,f,w,l};letter_fit(f,k,b);form_show(panel,1,b);return 1;
}
__attribute__((used)) int ai_treaty_inbox2925(P k,P scene,U automatic){
 P b=ui_base50();
 LetterView2925*v=letter_view(b);
 if(v->scene==scene&&valid(scene)&&raw(scene,0x60)==v->form){
  Letter2925 l;P w;
  if(!player_letter(k,b,&l,&w)||w!=v->world||l.round!=v->letter.round||
     l.sender!=v->letter.sender||l.human!=v->letter.human){
   form_show(form_child(v->form,"ai2925_letter",b),0,b);v->scene=0;
  }
 }
 if(!rep_unified_live2934(b)){
  if(((int(*)(P,P,U))(b+0x201747c))(k,scene,automatic))return 1;
 }else{
  U genuine[10];if(((int(*)(P,U*))(b+0x20208b8))(k,genuine)==1)
   return ((int(*)(P,P,U))(b+0x201747c))(k,scene,automatic);
 }
 if(rep_unified_live2934(b)&&rep_war_notice_open124(k,scene,b))return 1;
 return letter_open(k,scene,automatic,b);
}
