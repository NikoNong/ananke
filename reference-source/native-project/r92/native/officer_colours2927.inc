#pragma clang section text=".text147" rodata=".rodata147"
/* Name colour is presentation state. A preview never writes to the game or a save. */
#include "officer_looks2927.h"
#define LOOK_COUNT2927 (sizeof(officer_looks2927)/sizeof(officer_looks2927[0]))
enum { NAME_REGULAR2927, NAME_GOLD2927, NAME_RED2927 };

typedef struct { P98 cfg; U98 position,look; } OfficerRow2927;
typedef struct {
 P98 manager,begin,end;
 U98 count,ready;
 OfficerRow2927 rows[384];
} OfficerTable2927;

#define JL_OFFICER_TABLE2927 (JL_GOLD98+0x1000ul)
_Static_assert(JL_OFFICER_TABLE2927>JL_PLATE_LANG110 &&
 JL_OFFICER_TABLE2927+sizeof(OfficerTable2927)<JL_IDENTITY92,"officer table overlaps other scene state");

static P98 raw_pointer2927(P98 p){return p&0x00fffffffffffffful;}
static U98 look_start2927(U98 id){
 U98 lo=0,hi=LOOK_COUNT2927;
 while(lo<hi){U98 mid=lo+(hi-lo)/2;if(officer_looks2927[mid].id<id)lo=mid+1;else hi=mid;}
 return lo;
}
static const OfficerLook2927 *known_look2927(U98 id){
 U98 i=look_start2927(id);
 return i<LOOK_COUNT2927&&officer_looks2927[i].id==id?&officer_looks2927[i]:0;
}
static int matches_look2927(P98 cfg,const OfficerLook2927 *look){
 const char *a=text98(cfg+8),*en=text98(cfg+32),*pic=text98(cfg+56);
 const char *words=(const char*)officer_words2927;
 return *(U98*)cfg==look->id&&a&&en&&pic&&same98(a,words+look->zh)&&
        same98(en,words+look->en)&&same98(pic,words+look->photo);
}
static OfficerTable2927 *officer_table2927(P98 b){
 P98 game=*(P98*)(b+0x94edc0),manager=game?*(P98*)(game+0x168):0;
 if(!manager)return 0;
 P98 begin=*(P98*)(manager+0x1878),end=*(P98*)(manager+0x1880);
 if(!begin||end<=begin||((end-begin)&7)||(end-begin)/8>65536)return 0;
 OfficerTable2927 *s=(void*)(b+JL_OFFICER_TABLE2927);
 if(s->ready&&s->manager==manager&&s->begin==begin&&s->end==end)return s;
 s->ready=0;s->count=0;s->manager=manager;s->begin=begin;s->end=end;
 for(U98 j=0;j<(end-begin)/8;j++){
  P98 cfg=raw_pointer2927(((P98*)begin)[j]);if(!cfg)continue;
  U98 id=*(U98*)cfg;
  for(U98 i=look_start2927(id);i<LOOK_COUNT2927&&officer_looks2927[i].id==id;i++){
   if(!matches_look2927(cfg,officer_looks2927+i))continue;
   if(s->count>=sizeof(s->rows)/sizeof(s->rows[0]))return 0;
   s->rows[s->count++]=(OfficerRow2927){cfg,j,i};break;
  }
 }
 s->ready=1;return s;
}
static const OfficerLook2927 *verified_row2927(const OfficerTable2927 *s,const OfficerRow2927 *row){
 if(raw_pointer2927(((P98*)s->begin)[row->position])!=row->cfg)return 0;
 const OfficerLook2927 *look=officer_looks2927+row->look;
 return matches_look2927(row->cfg,look)?look:0;
}
static unsigned base_grade2927(U98 id,P98 b){
 const OfficerLook2927 *known=known_look2927(id);
 if(!known||!known->gold)return NAME_REGULAR2927;
 OfficerTable2927 *s=officer_table2927(b);if(!s)return 0;
 for(U98 i=0;i<s->count;i++){
  const OfficerLook2927 *row=officer_looks2927+s->rows[i].look;
  if(row->id==id&&row->gold&&verified_row2927(s,&s->rows[i]))return NAME_GOLD2927;
 }
 return NAME_REGULAR2927;
}
static unsigned appearance_grade2927(unsigned owner,unsigned skin,P98 b){
 const OfficerLook2927 *variant=known_look2927(skin);
 if(variant&&variant->owner==owner){
  if(variant->tier>=4)return NAME_RED2927;
  if(variant->gold)return NAME_GOLD2927;
 }
 return base_grade2927(owner,b);
}
typedef struct { U98 count,*ids,*owners; const unsigned char *owned,*worn; P98 *clones; } NameWard2927;
static NameWard2927 name_ward2927(P98 b){
 NameWard2927 w={*(U98*)(b+0x15b0000),*(U98**)(b+0x1e40050),*(U98**)(b+0x1e40058),
                 *(const unsigned char**)(b+0x1e40060),*(const unsigned char**)(b+0x1e40068),*(P98**)(b+0x1e400a8)};
 if(w.count>256||!w.ids||!w.owners||!w.owned||!w.worn)w.count=0;
 return w;
}
static int name_pointer2927(P98 cfg,const char *t){
 P98 p=raw_pointer2927((P98)t);
 return p==raw_pointer2927((P98)text98(cfg+8))||p==raw_pointer2927((P98)text98(cfg+32));
}
static U98 worn_skin2927(P98 cfg,U98 owner,P98 b){
 if(!cfg||!owner)return 0;
 U98 id=*(U98*)cfg;
 NameWard2927 w=name_ward2927(b);
 for(U98 i=0;i<w.count;i++){
  if(!w.owned[i]||!w.worn[i]||w.owners[i]!=owner)continue;
  const OfficerLook2927 *look=known_look2927(w.ids[i]);
  if(look&&look->owner==owner&&((w.clones&&raw_pointer2927(w.clones[i])==cfg)||
        (id==look->id&&matches_look2927(cfg,look))))return w.ids[i];
 }
 return 0;
}
static unsigned instance_grade2927(P98 cfg,U98 owner,P98 b){
 if(!cfg||!owner)return 0;
 U98 skin=worn_skin2927(cfg,owner,b);
 if(skin)return appearance_grade2927(owner,skin,b);
 OfficerTable2927 *s=officer_table2927(b);
 if(!s)return 0;
 for(U98 i=0;i<s->count;i++)if(s->rows[i].cfg==cfg){
  const OfficerLook2927 *look=verified_row2927(s,&s->rows[i]);
  if(look&&(look->id==owner||look->owner==owner))return look->gold?NAME_GOLD2927:base_grade2927(owner,b);
 }
 return 0;
}
/* Text-only callers can identify an actual record or an equipped clone, never an
 * unrelated general of the same name. Full instance binders take precedence. */
int gold_match98(const char *text,P98 b){
 if(!text||!*text)return 0;
 OfficerTable2927 *s=officer_table2927(b);if(!s)return 0;
 for(U98 i=0;i<s->count;i++){
  const OfficerRow2927 *row=s->rows+i;
  if(raw_pointer2927(((P98*)s->begin)[row->position])!=row->cfg||!name_pointer2927(row->cfg,text))continue;
  const OfficerLook2927 *look=verified_row2927(s,row);
  if(!look)continue;
  return look->owner?instance_grade2927(row->cfg,look->owner,b):look->gold;
 }
 NameWard2927 w=name_ward2927(b);
 if(w.clones)for(U98 i=0;i<w.count;i++)if(w.owned[i]&&w.worn[i]&&w.clones[i]){
  P98 clone=raw_pointer2927(w.clones[i]);
  if(name_pointer2927(clone,text))return appearance_grade2927(w.owners[i],w.ids[i],b);
 }
 return 0;
}
/* A standalone card can receive a config's actual name pointer even when
 * it has no General instance on its caller's stack. */
unsigned officer_worn_for_text2927(const char *text,P98 b){
 if(!text)return 0;
 NameWard2927 w=name_ward2927(b);
 for(U98 i=0;i<w.count;i++){
  if(!w.worn[i]||!w.owned[i])continue;
  const OfficerLook2927 *look=known_look2927(w.ids[i]);
  if(!look||look->owner!=w.owners[i])continue;
  P98 clone=w.clones?raw_pointer2927(w.clones[i]):0;
  if(clone&&name_pointer2927(clone,text))return w.ids[i];
 }
 OfficerTable2927 *s=officer_table2927(b);if(!s)return 0;
 for(U98 i=0;i<s->count;i++){
  const OfficerRow2927 *r=s->rows+i;
  const OfficerLook2927 *look=officer_looks2927+r->look;
  if(look->owner&&look->id>=65001&&look->id<=65025&&verified_row2927(s,r)&&name_pointer2927(r->cfg,text))
   return worn_skin2927(r->cfg,look->owner,b);
 }
 return 0;
}
unsigned officer_skin_owner2927(unsigned skin){
 const OfficerLook2927 *p=known_look2927(skin);return p?p->owner:0;
}
static inline void refresh98(P98 label,P98 b){
 P98 a=*(P98*)(label+0x1c0);
 if(a)((void(*)(P98))(b+0x3d7de8))(a);
 else if((a=*(P98*)(label+0x1c8)))((void(*)(P98))(b+0x3d2370))(a);
}
/* Source colours are the label's own engine colours, including its current alpha. */
static U98 painted2927(U98 style,U98 source){
 U98 luma=54u*(source&255u)+183u*((source>>8)&255u)+19u*((source>>16)&255u);
 int light_ink=luma>=128u*256u;
 U98 tint=style==NAME_RED2927?(light_ink?0x8088ffu:0x2934a6u):(light_ink?GOLD98_RGB:0x0e5483u);
 return (source&0xff000000u)|tint;
}
typedef struct { P98 label; U98 saved,style; } ColourSlot2927;
/* painting: re-entry guard. Portrait ticks and pressed-state recolors call
 * back into setText while a label is still being painted. Without it,
 * gold_apply -> refresh -> setText -> gold_apply never returns and the codex
 * stops taking touches. Injected code has no writable statics, so the flag
 * lives after the slots in the reserved, zero-filled colour state. */
typedef struct { U98 count,scratch; ColourSlot2927 slots[1024]; U98 painting; } ColourState2927;
#define JL_NAME_INK2927 (JL_OFFICER_TABLE2927+0x2000ul)
_Static_assert(JL_OFFICER_TABLE2927+sizeof(OfficerTable2927)<=JL_NAME_INK2927 &&
 JL_NAME_INK2927+sizeof(ColourState2927)<=JL_IDENTITY92,"officer colour state exceeds reservation");
static ColourSlot2927 *slot2927(ColourState2927 *s,P98 label,int create){
 unsigned start=(unsigned)((label>>4)^(label>>13))&1023u;
 for(unsigned j=0;j<1024;j++){
  ColourSlot2927 *v=&s->slots[(start+j)&1023u];
  if(v->label==label)return v;
  if(!v->label){if(create){v->label=label;s->count++;}return create?v:0;}
 }
 return 0;
}
static void drop_slot2927(ColourState2927 *s,ColourSlot2927 *slot){
 /* Back-shift the following collision cluster, so misses stay fast and releases
  * leave no permanent tombstones. Old widget addresses are never dereferenced. */
 unsigned j=(U98)(slot-s->slots);slot->label=0;s->count--;
 for(j=(j+1)&1023u;s->slots[j].label;j=(j+1)&1023u){
  ColourSlot2927 v=s->slots[j];s->slots[j].label=0;s->count--;
  *slot2927(s,v.label,1)=v;
 }
}
void officer_label_release2927(P98 label,P98 b){
 ColourState2927 *s=(void*)(b+JL_NAME_INK2927);
 ColourSlot2927 *v=s->count?slot2927(s,raw_pointer2927(label),0):0;
 if(v)drop_slot2927(s,v);
}
void gold_apply98(P98 label,int style,P98 b){
 label=raw_pointer2927(label);if(!label)return;
 ColourState2927 *s=(void*)(b+JL_NAME_INK2927);
 if(s->painting)return;
 if(!s->count&&!style)return;
 ColourSlot2927 *v=slot2927(s,label,0);
 if(!v&&!style)return;
 U98 *ink=(void*)(label+0x164),current=*ink,wanted=current;
 if(v){
  /* Keep the ink sampled the first time this label was coloured. A later
   * refresh or press writes a dark button colour into the widget; treating
   * that as the new source switches bright gold (#FFC400) to the dark brown
   * fallback 0x0e5483. Only the alpha may follow the engine. */
  v->saved=(current&0xff000000u)|(v->saved&0xffffffu);
 }else{
  v=slot2927(s,label,1);if(!v)return;
  v->saved=current;
 }
 if(style){v->style=(U98)style;wanted=painted2927(v->style,v->saved);}
 else{wanted=v->saved;drop_slot2927(s,v);}
 if(current!=wanted){
  *ink=wanted;s->painting=1;refresh98(label,b);s->painting=0;
 }
}
U98 gold_colour98(P98 label,U98 colour,P98 b){
 label=raw_pointer2927(label);ColourState2927 *s=(void*)(b+JL_NAME_INK2927);
 ColourSlot2927 *v=label&&s->count?slot2927(s,label,0):0;
 if(!v)return colour;
 if((*(U98*)(label+0x164)&0xffffffu)!=(painted2927(v->style,v->saved)&0xffffffu)){
  drop_slot2927(s,v);return colour;
 }
 v->saved=(colour&0xff000000u)|(v->saved&0xffffffu);
 return painted2927(v->style,v->saved);
}
const U98 *gold_colour_ptr98(P98 label,const U98 *colour,P98 b){
 if(!colour)return 0;
 U98 tinted=gold_colour98(label,*colour,b);
 if(tinted==*colour)return colour;
 ColourState2927 *s=(void*)(b+JL_NAME_INK2927);s->scratch=tinted;return &s->scratch;
}
void officer_preview2927(P98 label,U98 owner,U98 preview,P98 b){
 gold_apply98(label,appearance_grade2927(owner,preview,b),b);
}
extern void officer_update_title2927(P98 label,U98 owner,U98 skin,P98 b);
void officer_label_instance2927(P98 label,P98 g,P98 b){
 g=raw_pointer2927(g);
 P98 cfg=g?raw_pointer2927(*(P98*)(g+0x78)):0;
 U98 owner=g?id98(g):0,skin=worn_skin2927(cfg,owner,b);
 gold_apply98(label,skin?appearance_grade2927(owner,skin,b):instance_grade2927(cfg,owner,b),b);
 if(skin)officer_update_title2927(label,owner,skin,b);
}
void officer_finish2927(P98 label,U98 person,P98 b,U98 direct){
 U98 style=person?(direct?direct:base_grade2927(person,b)):0;
 gold_apply98(label,style,b);
}
