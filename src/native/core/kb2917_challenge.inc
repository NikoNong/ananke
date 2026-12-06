#include "difficulty2918.h"
/* Explicit new-game choice, never an AI strategy replacement. The ordinary
 * country difficulty/stars are untouched. The receipt is the saved authority;
 * this picker state is only an unconsumed request from the checked start path. */
#include "difficulty2917.h"
static A challenge_clean2917(A p){return p&0x00fffffffffffffful;}
static int challenge_ptr2917(A p){return p>=65536ul&&!(p&7ul);}
static void challenge_label2917(Kb2912*s,A b){
 const char*label=s->challenge_choice2917?
  (picker_english(b)?"Challenge: on":"挑战模式：开启"):
  (picker_english(b)?"Challenge: off":"挑战模式：关闭");
 text_raw(child(s->diplomacy_form2916,"kb2917_challenge_label",b),label,b);
 if(picker_english(b))text_raw(child(s->diplomacy_form2916,"kb2917_challenge_hint",b),
  "New game only: all AI, including allies and neutrals, start with 2x economy, supplies and culture. Players unchanged.",b);
}
static void challenge_toggle2917(A kernel,A event,A scene){
 (void)event;A b=ui_base50();Kb2912*s=st(b);
 if(!diplomacy_context2916(s,scene,kernel,b)||s->picker.mode||
    !is_on(child(s->diplomacy_form2916,"kb2912_cty_page",b)))return;
 s->challenge_choice2917=!s->challenge_choice2917;
 challenge_label2917(s,b);
}
static void challenge_bind2917(A scene,A b){
 Kb2912*s=st(b);
 s->challenge_choice2917=s->challenge_pending2917=0;
 s->challenge_era2917=s->challenge_country2917=0;
 bind(scene,"kb2917_challenge_toggle",challenge_toggle2917,b);
 challenge_label2917(s,b);
}
__attribute__((used)) U kb2917_challenge_level(A b){
 return difficulty_level2917(&((Receipts92*)(b+JL_RECEIPTS92))->live);
}
/* The genuine scheduler calls this once before world_open105 marks the fresh
 * world as opened. Every rejection consumes the request; no later callback,
 * restored save, canceled/reopened picker or repeated turn can issue a grant.
 * Both the receipt and resources are published without allocation, callbacks
 * or a save boundary. The original resource observer is the same audited
 * non-yielding 0x1f13088 path used by actions92's atomic grants. */
__attribute__((used)) void kb2917_challenge_enter(A raw_world,A b){
 Kb2912*k=st(b);U requested=k->challenge_pending2917,era=k->challenge_era2917;
 U player=k->challenge_country2917;
 k->challenge_pending2917=0;k->challenge_era2917=k->challenge_country2917=0;
 if(requested!=1)return;
 A world=challenge_clean2917(raw_world);Receipts92*s=(void*)(b+JL_RECEIPTS92);
 for(U i=0;i<s->live.count;i++)if(s->live.rows[i].key.domain==DIFFICULTY2918_DOMAIN)return;
 if(!challenge_ptr2917(world)||word(world,0x1f4)!=2||word(world,0x1f8)!=era||
    !era||era>31||era==18||era==27||!player||(s->reserved!=0&&s->reserved!=2)||s->loading||s->activeToken)return;
 if(receipts_command92(s,R92_VERSION,160,0)!=R92_VERSION||s->live.nextEvent)return;
 A manager=challenge_clean2917(ptr(world,0x290));if(!challenge_ptr2917(manager))return;
 A first=challenge_clean2917(ptr(manager,0x28)),last=challenge_clean2917(ptr(manager,0x30));
 if(!challenge_ptr2917(first)||last<=first||(last-first)%8ul||last-first>8192ul)return;
 U count=(U)((last-first)/8ul),players=0;
 typedef struct {A country;U id,ai,balance[3];} ChallengeCountry2917;
 ChallengeCountry2917 countries[1024];
 for(U i=0;i<count;i++){
  A c=challenge_clean2917(ptr(first,i*8u));if(!challenge_ptr2917(c))return;
  U id=word(c,0);if(id>=1048576u)return;
  for(U j=0;j<i;j++)if(countries[j].id==id||countries[j].country==c)return;
  U ai=*(unsigned char*)(c+0x138)!=0;
  if(id==player){if(ai)return;players++;}
  countries[i].country=c;countries[i].id=id;countries[i].ai=ai;
  for(U r=0;r<3;r++){
   U balance=word(c,0x70+r*4u)^0x7ead3u;
   if(balance>2147483647u)return;
   countries[i].balance[r]=balance;
  }
 }
 if(players!=1)return;
 U token=receipts_command92(s,s->live.revision,161,0);if(!token)return;
 if(!difficulty_stage2917(s,token,1)||receipts_command92(s,token,168,0)!=1){
  if(s->activeToken==token)receipts_command92(s,token,169,0);
  return;
 }
 for(U i=0;i<count;i++)if(countries[i].ai)for(U r=0;r<3;r++){
  U old=countries[i].balance[r];
  U value=old>2147483647u-old?2147483647u:old+old;
  if(value==old)continue;
  U encoded=value^0x7ead3u;A country=countries[i].country;
  ((void(*)(A,U,U))(b+0x1f13088))(country,0x70+r*4u,encoded);
  *(U*)(country+0x70+r*4u)=encoded;
 }
}
