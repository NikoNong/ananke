/* Read-only faction rules. Numeric values and troop lists come from the same
 * immutable profile as the executor. No save, ledger, turn, or reward entry
 * point is called here. All temporary state belongs to the caller's stack.
 */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "faction_details2913.h"
#include "faction_data2913.h"
#include "native_layout72.h"

typedef unsigned long FDAddr2913;
typedef struct {
 char *dst;
 unsigned cap,len;
 int failed;
} FDText2913;
typedef struct {
 FDAddr2913 base,kernel;
 unsigned language,era,country;
} FDContext2913;
/* A reused runtime whitelist can cover several countries. The generated
 * display view intersects it with this era/country's audited real roster. */

#ifdef CROWNLESS_FACTION_DETAILS_HOST
/* The host fixture supplies only language/dictionary plumbing. It links the
 * production immutable profile provider and this exact formatter. */
extern unsigned faction_details_host_language2913(void);
extern const char *faction_details_host_lookup2913(const char *key);
#else
extern FDAddr2913 ui_base50(void);
#endif

static FDText2913 fd_text(char *dst,unsigned cap){
 FDText2913 t={dst,cap,0,!dst||!cap};
 if(dst&&cap)dst[0]=0;
 return t;
}
/* Reject malformed UTF-8 instead of putting replacement text into a rule.
 * Stop before a complete code point if the destination is too short. The
 * public entry then clears both buffers and reports failure. */
static void fd_add(FDText2913 *t,const char *s){
 if(t->failed)return;
 if(!s){t->failed=1;return;}
 while(*s){
  unsigned char a=(unsigned char)s[0];unsigned n,i;
  if(a<0x80)n=1;
  else if(a>=0xc2&&a<=0xdf)n=2;
  else if(a>=0xe0&&a<=0xef)n=3;
  else if(a>=0xf0&&a<=0xf4)n=4;
  else {t->failed=1;return;}
  for(i=1;i<n;i++)if(((unsigned char)s[i]&0xc0)!=0x80){t->failed=1;return;}
  if((a==0xe0&&(unsigned char)s[1]<0xa0)||
     (a==0xed&&(unsigned char)s[1]>=0xa0)||
     (a==0xf0&&(unsigned char)s[1]<0x90)||
     (a==0xf4&&(unsigned char)s[1]>=0x90)) {t->failed=1;return;}
  if(n>=t->cap-t->len){t->failed=1;return;}
  for(i=0;i<n;i++)t->dst[t->len++]=s[i];
  t->dst[t->len]=0;s+=n;
 }
}
static void fd_num(FDText2913 *t,unsigned value){
 char reverse[16],normal[16];unsigned n=0,i;
 do{reverse[n++]=(char)('0'+value%10);value/=10;}while(value);
 for(i=0;i<n;i++)normal[i]=reverse[n-i-1];
 normal[n]=0;
 fd_add(t,normal);
}
static void fd_percent(FDText2913 *t,unsigned q){
 fd_num(t,q/10);
 if(q%10){fd_add(t,".");fd_num(t,q%10);}
 fd_add(t,"%");
}
static int fd_same(const char *a,const char *b){
 if(!a||!b)return a==b;
 while(*a&&*a==*b){a++;b++;}return *a==*b;
}
static int fd_context(FDContext2913 *c){
 c->base=0;c->kernel=0;c->language=0;
#ifdef CROWNLESS_FACTION_DETAILS_HOST
 c->language=faction_details_host_language2913();
#else
 c->base=ui_base50();if(!c->base)return 0;
 c->language=*(const unsigned char *)(c->base+JL_PLATE_LANG110);
#endif
 return c->language==1||c->language==2;
}
static const char *fd_lookup(FDContext2913 *c,const char *key){
 const char *s;
#ifdef CROWNLESS_FACTION_DETAILS_HOST
 (void)c;s=faction_details_host_lookup2913(key);
#else
 if(!c->kernel)c->kernel=((FDAddr2913(*)(void))(c->base+0x1dcb3c))();
 s=c->kernel?((const char *(*)(FDAddr2913,const char *))(c->base+0x1de71c))(c->kernel,key):0;
#endif
 /* The engine returns the input key when a translation is absent. */
 return s&&*s&&!fd_same(s,key)?s:0;
}
static const char *fd_name(FDContext2913 *c,const char *prefix,unsigned id){
 char key[64];FDText2913 t=fd_text(key,sizeof(key));
 fd_add(&t,prefix);fd_num(&t,id);
 return t.failed?0:fd_lookup(c,key);
}
static void fd_places(FDText2913 *t,unsigned mask,int en){
 unsigned seen=0;
 if(!mask||(mask&~(F2913_CITY|F2913_FORT|F2913_PORT))){t->failed=1;return;}
 if(mask&F2913_CITY){fd_add(t,en?"cities":"城市");seen=1;}
 if(mask&F2913_FORT){if(seen)fd_add(t,en?", ":"、");fd_add(t,en?"forts":"要塞");seen=1;}
 if(mask&F2913_PORT){if(seen)fd_add(t,en?", ":"、");fd_add(t,en?"ports":"港口");}
}
static unsigned fd_first(FDContext2913 *c,unsigned block){
 return faction_profile_display_army2913(c->era,c->country,block,0);
}
static void fd_units(FDText2913 *t,FDContext2913 *c,unsigned block){
 for(unsigned i=0;i<64;i++){
  unsigned id=faction_profile_display_army2913(c->era,c->country,block,i);
  if(!id){if(!i)t->failed=1;return;}
  const char *name=id?fd_name(c,"unit_name_",id):0;
  /* Some upstream English unit keys are absent. The generated pool contains
   * reviewed technical names only for those gaps; an existing translation
   * always wins, and other language boundaries remain unchanged. */
  if(!name)name=faction_profile_unit_text2913(id,c->language);
  if(!name){t->failed=1;return;}
  if(i)fd_add(t,c->language==2?", ":"、");
  fd_add(t,name);
 }
 /* Do not silently omit additional eligible units. */
 if(faction_profile_display_army2913(c->era,c->country,block,64))t->failed=1;
}
static void fd_recruit(FDText2913 *t,FDContext2913 *c,const FactionProfile2913 *p){
 int en=c->language==2;
 fd_add(t,en?"\n\nRecruitment\nEligible units: ":"\n\n征募\n适用兵种：");
 fd_units(t,c,F2913_RECRUIT);
 fd_add(t,en?".\nThe timer starts on your first normal turn after this rule becomes active. After ":"。\n从首次轮到本国行动开始计时，等待 ");
 fd_num(t,p->recruit_initial_delay);
 fd_add(t,en?" further turns of your country, receive ":" 个本国回合后获得 ");fd_num(t,p->recruit_slots);
 fd_add(t,en?(p->recruit_slots==1?" recruitment credit; then receive the same number every ":" recruitment credits; then receive the same number every "):" 个征募名额；此后每 ");fd_num(t,p->recruit_every);
 fd_add(t,en?" turns of your country. Hold at most ":" 个本国回合获得同样数量，最多积存 ");fd_num(t,p->recruit_bank_cap);
 fd_add(t,en?(p->recruit_bank_cap==1?" credit.":" credits."):" 个。");
 fd_add(t,en?" Existing battles start this timer when the rule is first observed; missed turns are not back-paid.\nLocations: ":"旧战局从首次应用该规则时开始计时，不补发此前名额。\n可用地点：");
 fd_places(t,p->recruit_place_mask,en);
 fd_add(t,en?". Hold the location for a complete turn. Each successful discounted purchase spends one credit and costs ":"，须由本国稳定占有完整一回合。享受优惠并成功招募一支适用部队，消耗一个名额，经济花费为原结算价的 ");
 fd_percent(t,p->recruit_economy_q);
 fd_add(t,en?" of the original settled economic price, with a minimum of 1 when that price is positive. Material and culture costs, unlocks, terrain, force limits, and the original recruitment restrictions still apply. These credits apply to normal recruitment. A failed, cancelled, or undiscounted purchase spends none.":"；原价为正时，优惠后的经济花费最低为 1。物资、文化花费，以及科技、地形、兵力上限和原有招募条件照常生效。名额只用于普通招募；取消、失败或未产生优惠，均不消耗名额。");
}
static void fd_rest(FDText2913 *t,FDContext2913 *c,const FactionProfile2913 *p){
 int en=c->language==2;
 fd_add(t,en?"\n\nGarrison recovery\nEligible units: ":"\n\n驻军整补\n适用兵种：");
 fd_units(t,c,F2913_REST);
 fd_add(t,en?".\nLocation: ":"。\n驻守位置：");
 if(p->rest_place_mask&(F2913_CITY|F2913_FORT)){
  fd_add(t,en?"owned ":"本国");fd_places(t,p->rest_place_mask&(F2913_CITY|F2913_FORT),en);
 }
 if(p->rest_place_mask&F2913_PORT){
  if(p->rest_place_mask&(F2913_CITY|F2913_FORT))fd_add(t,en?"; ships must occupy ":"；海军须停留在");
  fd_add(t,en?"a sea tile next to an owned port":"本国港口相邻的海格");
 }
 if(!p->rest_place_mask||(p->rest_place_mask&~7u))t->failed=1;
 fd_add(t,en?". Remain for a complete turn of your country without moving or attacking. At the next normal turn, an eligible unit below full strength recovers ":"。驻守完整的一个本国回合，期间不移动、不攻击；下个正常回合为符合条件且兵力未满的部队恢复 ");
 fd_num(t,p->rest_hp);
 fd_add(t,en?" strength, capped at that unit's normal maximum. At most ":" 点兵力，最多恢复至该部队的原有上限。每次结算全国最多 ");
 fd_num(t,p->rest_country_slots);
 fd_add(t,en?(p->rest_country_slots==1?" unit per country and ":" units per country and "):" 支，每处最多 ");fd_num(t,p->rest_city_slots);
 fd_add(t,en?" per location benefit in one settlement. No general is required.":" 支。无需将领。");
}
static void fd_capture(FDText2913 *t,FDContext2913 *c,const FactionProfile2913 *p){
 int en=c->language==2;
 fd_add(t,en?"\n\nAfter taking a city\nEligible units: ":"\n\n攻城支援\n适用兵种：");
 fd_units(t,c,F2913_CAPTURE);
 fd_add(t,en?".\nEnter a hostile city with a unit and still own it after ":"。\n由部队进入敌对城市，并在入城后的第 ");
 fd_num(t,p->capture_hold_turns);
 fd_add(t,en?(p->capture_hold_turns==1?" further normal turn of your country.":" further normal turns of your country."):" 个本国正常回合仍占有该城。");
 fd_add(t,en?" Only cities qualify; forts, ports, and diplomatic transfers do not. Each map location can register this event only once in the entire battle, across all countries.\nAt most ":"只计城市，不计要塞、港口或外交转让；整个战局内，同一地点只登记一次，所有国家共用这个限制。\n每次本国正常回合最多结算 ");
 fd_num(t,p->capture_country_slots);
 fd_add(t,en?(p->capture_country_slots==1?" pending city event settles per normal turn of your country.":" pending city events settle per normal turn of your country."):" 处。");
 fd_add(t,en?" During the wait, the city must remain yours and the original entrant must survive without changing country or unit type. ":"等待期间，该城必须持续归本国所有，原入城部队须存活，且不能转国或更换兵种。");
 if(p->capture_hp){
  fd_add(t,en?"If the original entrant is still in that city, it recovers ":"原入城部队仍在该城时，为其恢复 ");fd_num(t,p->capture_hp);
  fd_add(t,en?" strength, capped at its normal maximum. This benefit is not transferred to a replacement garrison.":" 点兵力，最多恢复至其原有上限；不会转给后来换入的驻军。");
 }
 if(p->capture_recruit_slots){
  fd_add(t,en?"\nReceive ":"\n获得 ");fd_num(t,p->capture_recruit_slots);
  fd_add(t,en?(p->capture_recruit_slots==1?" recruitment credit bound to that city. Eligible purchases: ":" recruitment credits bound to that city. Eligible purchases: "):" 个绑定该城的征募名额，可用于：");
  fd_units(t,c,F2913_RECRUIT);
  fd_add(t,en?". Each successful discounted purchase spends one credit and pays ":"。每次享受优惠并成功招募，消耗一个名额，经济花费为原结算价的 ");
  fd_percent(t,p->recruit_economy_q);
  fd_add(t,en?" of the original settled economic price (minimum 1 for a positive price). Material and culture costs and the original recruitment requirements remain in force. Unused city credits expire if the city is lost.":"（原价为正时最低为 1）；物资、文化花费和原有招募条件照常生效。失去该城时，未用的绑定名额失效。");
  if(p->capture_battle_limit){
   fd_add(t,en?" At most ":"本国每场战局最多成功使用 ");fd_num(t,p->capture_battle_limit);
   fd_add(t,en?" successful purchases per country with these city credits in one battle.":" 次此类名额。");
  }
 }
}

static void fd_trade(FDText2913 *t,FDContext2913 *c,const FactionProfile2913 *p){
 int en=c->language==2;
 if(p->trade_economy_q!=800||!p->trade_ports_min){t->failed=1;return;}
 fd_add(t,en?"\n\nPort trade\nHold at least ":"\n\n港口贸易\n稳定拥有至少 ");fd_num(t,p->trade_ports_min);
 fd_add(t,en?(p->trade_ports_min==1?" stable owned port.":" stable owned ports."):" 座港口时，");
 fd_add(t,en?" The base exchange price changes from 5 economy for 1 material to 4 for 1. The original market fluctuation still applies, including level-6 cities. If the port condition or the market quote changes before confirmation, select the trade again using its updated price.":"每 1 点物资的基础兑换价由 5 点经济降为 4 点。原有市场行情浮动照常生效，6 级城市也保留行情浮动。确认前若港口条件或行情变化，需要按刷新后的价格重新选择交易。");
}

__attribute__((used)) int faction_ops_details_ui_copy(unsigned era,unsigned country,
                                 char *title,unsigned title_cap,
                                 char *body,unsigned body_cap){
 FDText2913 heading=fd_text(title,title_cap),text=fd_text(body,body_cap);
 FDContext2913 context;
 const FactionProfile2913 *p;
 int title_only=!body&&!body_cap,en;
 if(heading.failed||(!title_only&&text.failed)||!era||!country||!fd_context(&context))goto failed;
 context.era=era;context.country=country;
 p=faction_profile2913(era,country);if(!p)goto failed;
 en=context.language==2;
 fd_add(&heading,faction_profile_text2913(en?p->title_en:p->title_zh));
 if(heading.failed||!heading.len)goto failed;
 if(title_only)return 1;
 fd_add(&text,en?"Applies to the selected country in this era: ":"适用范围：当前时代的");
 {const char *name=fd_name(&context,"country_",country);fd_add(&text,name?name:(en?"your country":"当前国家"));}
 fd_add(&text,en?".\nBase income: your country's existing economy, material, and culture income continues under its original rules. The benefits below have their own conditions.":"。\n基础收入：经济、物资、文化沿用本国原有结算；下列招募和补兵收益另按各自条件生效。");
 if(p->recruit_every&&fd_first(&context,F2913_RECRUIT)){
  if(!p->recruit_slots||!p->recruit_bank_cap||!p->recruit_economy_q)goto failed;
  fd_recruit(&text,&context,p);
 }
 if(p->rest_hp&&fd_first(&context,F2913_REST)){
  if(!p->rest_country_slots||!p->rest_city_slots)goto failed;
  fd_rest(&text,&context,p);
 }
 if((p->capture_hp||p->capture_recruit_slots)&&fd_first(&context,F2913_CAPTURE)){
  if(!p->capture_country_slots||!p->capture_hold_turns)goto failed;
  fd_capture(&text,&context,p);
 }
 if(p->trade_economy_q&&p->trade_economy_q!=1000)fd_trade(&text,&context,p);
 if(p->rest_hp||p->capture_hp)
  fd_add(&text,en?"\n\nA unit receives at most one faction recovery per turn of its country; garrison and capture recovery do not stack.":"\n\n同一部队每个本国回合只领取一次派系补兵，驻军整补与攻城补兵不叠加。");
 if(text.failed||!text.len)goto failed;
 return 1;
failed:
 if(title&&title_cap)title[0]=0;
 if(body&&body_cap)body[0]=0;
 return 0;
}

#include "faction_details2913_ui.inc"
