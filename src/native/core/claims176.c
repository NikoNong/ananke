/* Country-claim presentation and route selection. Original routes retain their
 * upstream requirements. Exact scenario rows add reviewed restoration
 * conditions through the existing transaction; save format remains upstream.
 * Keep Android allocation tags when calling the native widget/manager APIs. */
#pragma clang section text=".text147" rodata=".rodata147"
static const char cr_claims_j_note_exclusive_zh[] __attribute__((section(".rodata2928"))) = "（将领专属兵种，非国家特色）";
static const char cr_claims_j_note_exclusive_en[] __attribute__((section(".rodata2928"))) = " (general-exclusive unit, not a national unique)";
static const char cr_claims_j_note_tech_zh[] __attribute__((section(".rodata2928"))) = "（需本国科技第{1}级）";
static const char cr_claims_j_note_tech_en[] __attribute__((section(".rodata2928"))) = " (requires own Lv {1} technology)";
static const char cr_claims_j_troops_title_zh[] __attribute__((section(".rodata2928"))) = "兵种变化（宣称后新招募的部队）";
static const char cr_claims_j_troops_title_en[] __attribute__((section(".rodata2928"))) = "Unit changes (units newly recruited after the claim)";
static const char cr_claims_j_lock_tech_zh[] __attribute__((section(".rodata2928"))) = "需要本国第{1}级科技：{2}";
static const char cr_claims_j_lock_tech_en[] __attribute__((section(".rodata2928"))) = "Required own Lv {1}: {2}";
static const char cr_claims_j_troops_na_zh[] __attribute__((section(".rodata2928"))) = "不适用。";
static const char cr_claims_j_troops_na_en[] __attribute__((section(".rodata2928"))) = "Not applicable.";
static const char cr_claims_j_troops_same_zh[] __attribute__((section(".rodata2928"))) = "与当前国家相同。";
static const char cr_claims_j_troops_same_en[] __attribute__((section(".rodata2928"))) = "Same as the current country.";
static const char cr_claims_j_troops_gone_zh[] __attribute__((section(".rodata2928"))) = "不再可招";
static const char cr_claims_j_troops_gone_en[] __attribute__((section(".rodata2928"))) = "No longer recruitable";
#include "ui50.h"
#include "claims_routes2913.h"
typedef unsigned long A;
extern void claims_fill_stock176(void),claims_detail_stock176(void);
extern void claims_open_stock176(A,A,A),claims_apply_stock176(A,unsigned);
extern unsigned append92(char*,unsigned,unsigned,const char*),number92(char*,unsigned,unsigned,unsigned);
static A clean(A p){return p&0x00fffffffffffffful;}
static A ptr(A p,unsigned off){return p?*(A*)(clean(p)+off):0;}
static unsigned word(A p,unsigned off){return p?*(unsigned*)(clean(p)+off):0;}
static A find(A b,A p,const char*s){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,s):0;}
static int shown(A p){return p&&*(unsigned char*)(clean(p)+0x154);}
static void show(A b,A p,int v){if(p&&shown(p)!=!!v)((void(*)(A,int))(b+0x2e5740))(p,v);}
static void text(A b,A p,const char*s){if(p)((void(*)(A,const char*))(b+0x2eb5b4))(p,s);}
static void label(A b,A p,const char*id,const char*s){text(b,find(b,p,id),s);}
static unsigned *state(A b,unsigned off){return (unsigned*)(b+0x16d1000+off);}
static A owner(A b){return *(A*)(b+0x16d1020);}
static A form(A b){return *(A*)(b+0x16d1000);}
static A country(A b){A m=ptr(owner(b),0x140);return m?((A(*)(A))(b+0x1b7578))(m):0;}
static A kernel(A b){return ptr(owner(b),0x10);}
static unsigned mode(A b){A k=kernel(b);return k?((unsigned(*)(A,const char*))(b+0x1ddc9c))(k,"BattleMode"):0;}
static int extended(A b){unsigned m=*(unsigned*)(b+0x16df004);return *(unsigned*)(b+0x16df000)&&(m==1||m==4);}
static A cfg(A b,unsigned id){A d=ptr(kernel(b),0x168);return d?((A(*)(A,unsigned))(b+0x1976f4))(d,id):0;}
static int real(A b,unsigned id){return id&&id!=1000&&word(cfg(b,id),0)==id;}
static void key(char*out,const char*p,unsigned i){unsigned n=append92(out,0,80,p);number92(out,n,80,i);}
static const char *name(A b,unsigned id){
 char s[80];key(s,"country_",id);A k=kernel(b);
 const char*t=k?((const char*(*)(A,const char*))(b+0x1de71c))(k,s):0;
 if(t&&*t){unsigned i=0;while(s[i]&&s[i]==t[i])i++;if(s[i]!=t[i])return t;}
 return "国家名称暂不可用";
}
static const unsigned claim_need_offsets2913[5]={0x1631000,0x1633000,0x1635000,0x1637000,0x1639000};
/* Resolve the original identity stored by the stock claim extension, not the
 * changed CountrySettings pointer. Both epoch and the exact source row must
 * still match, including after loading a claimed game. */
static const ClaimRoute2913 *claim_route2913(A b,unsigned target){
 unsigned origin=*state(b,0x34),candidate=0;
 for(unsigned i=0;i<sizeof(claim_routes2913)/sizeof(claim_routes2913[0]);i++)if(claim_routes2913[i].origin==origin&&claim_routes2913[i].target==target)candidate=1;
 if(!candidate||mode(b)!=2)return 0;
 A k=kernel(b),db=ptr(k,0x168);unsigned era=k?((unsigned(*)(A,const char*))(b+0x1ddc9c))(k,"BattleIdent"):0;
 A row=db?((A(*)(A,unsigned,unsigned))(b+0x19eb5c))(db,era,origin):0;
 if(!row)return 0;
 for(unsigned i=0;i<sizeof(claim_routes2913)/sizeof(claim_routes2913[0]);i++){const ClaimRoute2913*r=&claim_routes2913[i];
  if(r->origin==origin&&r->target==target&&r->era==era&&r->row==word(row,0))return r;
 }return 0;
}
static int claim_candidate2913(A b,unsigned target){
 for(unsigned i=0;i<sizeof(claim_routes2913)/sizeof(claim_routes2913[0]);i++)if(claim_routes2913[i].origin==*state(b,0x34)&&claim_routes2913[i].target==target)return 1;
 return 0;
}
static unsigned claim_need2913(A b,unsigned target,unsigned metric){
 const ClaimRoute2913*r=claim_route2913(b,target);
 return r?r->need[metric]:target<2048?*(unsigned*)(b+claim_need_offsets2913[metric]+target*4):0;
}
static int claim_tech2913(A b,A c,const ClaimRoute2913*r){
 if(!r->tech_level)return 1;
 A t=ptr(c,0x18);unsigned done=word(t,0x4c);
 if(!t||done<r->tech_level||done>5)return 0;
 /* Both actual fifth-level branches are valid. A generic map-tech level or
  * the numeric completed-level counter alone never unlocks this declaration. */
 for(unsigned i=0;i<2;i++)if(r->tech_choices[i]&&(((unsigned(*)(A,unsigned))(b+0x21ac74))(t,r->tech_choices[i])&1))return 1;
 return 0;
}
static int claim_ready2913(A b,const ClaimRoute2913*r){
 A c=country(b);if(!c||word(ptr(c,8),0)!=r->origin)return 0;
 unsigned funcs[3]={0x1fd154,0x1fd168,0x1fd17c};
 for(unsigned i=0;i<5;i++){
  int have=i<3?((int(*)(A))(b+funcs[i]))(c):i==3?((int(*)(unsigned))(b+0xdcc000))(word(c,0)):((int(*)(A))(b+0x16f59fc))(c);
  if(have<0||(unsigned)have<r->need[i])return 0;
 }
 for(unsigned i=0;i<r->city_count;i++)if(!((int(*)(A,unsigned))(b+0x16f59e0))(c,r->cities[i]))return 0;
 return claim_tech2913(b,c,r);
}
static unsigned status(A b,unsigned slot){
 unsigned id=state(b,0x100)[slot],tier=slot/5+1;
 if(!real(b,id))return 6;
 const ClaimRoute2913*r=claim_route2913(b,id);
 if(claim_candidate2913(b,id)&&(!r||tier!=r->tier))return 6;
 if(word(ptr(country(b),8),0)==id)return 1;
 if(!extended(b)&&state(b,0x60)[tier-1])return state(b,0x60)[tier-1]==id?1:2;
 if(((int(*)(unsigned))(b+0x16f493c))(id))return 3;
 if(!extended(b)&&tier!=*state(b,0x74))return 4;
 if(*(unsigned*)(b+0x1630000)!=1)return 7;
 if(r)return claim_ready2913(b,r)?0:5;
 return ((int(*)(unsigned))(b+0x16f5a34))(id)?0:5;
}
/* The appended payload has no runtime RELATIVE relocations for compiler-made
 * pointer tables. Keep these literal selections as PC-relative branches. */
static __attribute__((noinline,optnone)) const char *reason(unsigned s){
 return s==0?"条件已满足，可以宣称":s==1?"已完成此项宣称":s==2?"本档已选择其他国家":s==3?"该国家仍在地图上，当前不能宣称":s==4?"先完成前一条有效档位的宣称":s==5?"尚未满足条件，请查看下方进度":s==7?"宣称条件暂未载入，请关闭后重试":"当前没有可用宣称目标";
}
static __attribute__((noinline,optnone)) const char *brief(unsigned s){return s==0?"可宣称":s==1?"已完成":s==2?"本档已选择":s==3?"目标国家仍在场":s==4?"后续档位":s==5?"条件不足":s==7?"条件未载入":"暂无目标";}
static __attribute__((noinline,optnone)) const char *metric_name(unsigned i){return i==0?"经济":i==1?"工业":i==2?"文化":i==3?"外交点":"城市数量";}
static __attribute__((noinline,optnone)) const char *old_prefix(unsigned i){return i==0?"btn_country_replace_item_":i==1?"disabled_country_replace_item_":"occupied_country_replace_item_";}
/* The stock table cache stores (rowId, countryId, firstPair, pairCount),
 * but stock selection compared countryId only. Resolve the current epoch's
 * exact ConquerCountrySettings row before copying its existing route. */
__attribute__((used)) void claims_fill176(void){
 claims_fill_stock176();A b=ui_base50();unsigned *slots=state(b,0x100);
 if(mode(b)==2){
  A k=kernel(b),db=ptr(k,0x168);unsigned epoch=k?((unsigned(*)(A,const char*))(b+0x1ddc9c))(k,"BattleIdent"):0;
  unsigned base=*state(b,0x34);A row=db?((A(*)(A,unsigned,unsigned))(b+0x19eb5c))(db,epoch,base):0;
  for(unsigned i=0;i<25;i++)slots[i]=0;
  unsigned count=*(unsigned*)(b+0x16d2000),used[5];for(unsigned i=0;i<5;i++)used[i]=0;
  if(row&&count<=4096){unsigned rowid=word(row,0);
   for(unsigned i=0;i<count;i++){
    const unsigned*r=(const unsigned*)(b+0x1500000+i*16);
    if(r[0]!=rowid||r[1]!=base)continue;
    if(r[2]>131072||r[3]>512||r[3]>131072-r[2])break;
    for(unsigned j=0;j<r[3];j++){
     const unsigned*p=(const unsigned*)(b+0x1520000+(r[2]+j)*8);unsigned id=p[0],tier=p[1];
     if(tier<1||tier>5||used[tier-1]>=5||!real(b,id))continue;
     slots[(tier-1)*5+used[tier-1]++]=id;
    }break;
   }
   for(unsigned j=0;j<sizeof(claim_routes2913)/sizeof(claim_routes2913[0]);j++){const ClaimRoute2913*r=&claim_routes2913[j];
    if(r->era!=epoch||r->row!=rowid||r->origin!=base||!real(b,r->target))continue;
    unsigned duplicate=0;for(unsigned q=0;q<25;q++)if(slots[q]==r->target)duplicate=1;
    if(!duplicate&&used[r->tier-1]<5)slots[(r->tier-1)*5+used[r->tier-1]++]=r->target;
   }
  }
 }else for(unsigned i=0;i<25;i++)if(!real(b,slots[i]))slots[i]=0;
 ((unsigned(*)(void))(b+0x16f4ac8))();
}
static unsigned add(char*s,unsigned n,unsigned cap,const char*t){return append92(s,n,cap,t);}
static unsigned num(char*s,unsigned n,unsigned cap,unsigned v){return number92(s,n,cap,v);}
static unsigned measure(const char*s,unsigned columns){unsigned lines=1,col=0;
 for(unsigned i=0;s[i];i++){unsigned char c=s[i];if(c=='\n'){lines++;col=0;}else if((c&0xc0)!=0x80){col+=c<128?1:2;if(col>=columns){lines++;col=0;}}}return lines;
}
static void metric(A b,char*s,unsigned*n,unsigned cap,const char*what,unsigned current,unsigned need){
 *n=add(s,*n,cap,what);*n=add(s,*n,cap,"  ");*n=num(s,*n,cap,current);*n=add(s,*n,cap," / ");*n=num(s,*n,cap,need);*n=add(s,*n,cap,current>=need?"  已满足\n":"  未满足\n");
}
/* J：宣称面板里 J 新增/改动的文字都按 key 从当前语言的文本表取。取字串走
 * CKernel::GetString(0x1de71c，入口 B 0x6f17b8c，最终落到按 locstrings.xml 的
 * language 载入的 stringtable_<语言>.ini)，与国家名、兵种名同一个函数。
 * 回退：返回空指针、空串或原 key（=表里没有）时，用内置文字；内置文字按
 * 当前文本表的原版键 need_tech 判断语言：首字节是 ASCII 用英文，否则用中文。 */
static int same_key(const char*k,const char*t){unsigned i=0;while(k[i]&&k[i]==t[i])i++;return k[i]==t[i];}
static const char *lookup_k(A b,A kn,const char*k){
 const char*t=kn?((const char*(*)(A,const char*))(b+0x1de71c))(kn,k):0;
 return t&&*t&&!same_key(k,t)?t:0;
}
static int english_k(A b,A kn){const char*t=lookup_k(b,kn,"need_tech");return t&&(unsigned char)t[0]<0x80;}
static const char *tx_k(A b,A kn,const char*key,const char*zh,const char*en){const char*t=lookup_k(b,kn,key);return t?t:english_k(b,kn)?en:zh;}
/* 把 {1}/{2} 换成参数；其他字符原样。按 UTF-8 字符边界分段写入，长度受 cap 限制。 */
static unsigned put(char*s,unsigned n,unsigned cap,const char*f,const char*a1,const char*a2){
 char seg[128];unsigned m=0;
 for(unsigned i=0;f&&f[i];i++){
  if(f[i]=='{'&&(f[i+1]=='1'||f[i+1]=='2')&&f[i+2]=='}'){seg[m]=0;n=add(s,n,cap,seg);m=0;n=add(s,n,cap,f[i+1]=='1'?a1:a2);i+=2;continue;}
  if(m+8>=sizeof(seg)&&((unsigned char)f[i]&0xc0)!=0x80){seg[m]=0;n=add(s,n,cap,seg);m=0;}
  if(m+1<sizeof(seg))seg[m++]=f[i];
 }
 seg[m]=0;return add(s,n,cap,seg);
}
static unsigned put_num(char*s,unsigned n,unsigned cap,const char*f,unsigned v,const char*a2){char d[16];number92(d,0,sizeof(d),v);return put(s,n,cap,f,d,a2);}
#define TX(b,key,zh,en) tx_k(b,kernel(b),key,zh,en)
static __attribute__((noinline,optnone)) const char *claim_city2913(A b,unsigned id,int en){
 char label_key[80];key(label_key,id<10?"battle_cityname_00":id<100?"battle_cityname_0":"battle_cityname_",id);
 const char*localized=lookup_k(b,kernel(b),label_key);
 if(localized)return localized;
 if(id==965||id==586)return en?"Winchester":"温切斯特";
 if(id==425)return en?"London":"伦敦";
 if(id==522)return en?"York":"约克";
 if(id==1803)return en?"Jorvik":"约维克";
 if(id==71)return en?"Constantinople":"君士坦丁堡";
 if(id==724)return en?"Nicaea":"尼西亚";
 if(id==1678)return en?"Moscow":"莫斯科";
 if(id==1698)return en?"Novgorod":"大诺夫哥罗德";
 if(id==1701)return en?"Tver":"特维尔";
 if(id==1674)return en?"Ryazan":"梁赞";
 return en?"Unknown city":"城市名称缺失";
}
static unsigned claim_details2913(A b,char*s,unsigned n,unsigned cap,unsigned target){
 const ClaimRoute2913*r=claim_route2913(b,target);if(!r)return n;
 A c=country(b);int en=english_k(b,kernel(b));
 n=add(s,n,cap,en?"\nRequired cities (currently owned)":"\n必须由本国实际控制的城市");
 n=add(s,n,cap,"\n");
 for(unsigned i=0;i<r->city_count;i++){
  int held=c&&((int(*)(A,unsigned))(b+0x16f59e0))(c,r->cities[i]);
  n=add(s,n,cap,claim_city2913(b,r->cities[i],en));
  n=add(s,n,cap,held?(en?"  Owned\n":"  已控制\n"):(en?"  Not owned\n":"  未控制\n"));
 }
 if(r->tech_level){
  n=add(s,n,cap,en?"Own national technology Lv 5 (either branch)  ":"本国国家科技第5级（两列任一）  ");
  n=add(s,n,cap,claim_tech2913(b,c,r)?(en?"Completed\n":"已完成\n"):(en?"Not completed\n":"未完成\n"));
  n=add(s,n,cap,en?"The existing unit technology and city gates still apply after the claim.\n":"宣称后各兵种原有科技与城市门槛继续生效。\n");
 }
 return add(s,n,cap,en?"Cities, technology and resources are checked again when confirming; no resources are spent if conditions fail.\n":"确认时会重新检查城市、科技与资源；条件不足不扣除资源。\n");
}
/* J：宣称后的兵种变化预览。招兵界面 CSceneBuildArmy(0x2b7724) 对每个兵种大类调用
 * 0x19d264(db,大类,**(CCountry+8),0) 取本国兵种行；宣称交易只把 CCountry+8 换成目标
 * CountrySettings 行，所以宣称后新招募自动按目标国家的特色兵种。这里用同一个函数
 * 分别代入当前国家和目标国家，只读比较，不改招兵、不写存档。 */
static A troop(A b,A db,unsigned kind,unsigned country){
 A slot=db+0x1df8+(A)kind*0x18,first=*(A*)slot,last=*(A*)(slot+8);
 if(!first||last<first||((last-first)&7)||last-first>0x8000)return 0;
 if(first==last)return 0;
 return ((A(*)(A,unsigned,unsigned,unsigned))(b+0x19d264))(db,kind,country,0);
}
/* 原作者在 ArmySettings 载入钩子(0xdcc700)里把 ExclusiveGeneralId 存进 0x16b3000 的
 * 4096 格开放寻址表（键 Id，值将领 Id；探测方式同 0xdcc96c）。城市招兵不读它，
 * 只有外交换兵候选(0xdcc900)按部队将领过滤。这里只读，用来在预览里标注。 */
static unsigned exclusive_general(A b,unsigned id){
 const unsigned *t=(const unsigned*)(b+0x16b3000);unsigned h=(id^(id>>12))&0xfff;
 for(unsigned i=0;i<0x1000;i++){const unsigned *e=t+((h+i)&0xfff)*2;if(!e[0])return 0;if(e[0]==id)return e[1];}
 return 0;
}
/* 科技树：CCountryTech(=CCountry+0x18) 的 +8 在国家初始化时(0x21a3e0)按当时的国家
 * 一次性取 0x199c88(db,国家,BattleAge)，宣称和读档都不重取；树是左右两列各 5 级
 * (std::vector<科技行*>，+0 和 +0x18)。 */
static int tech_in_tree(A tree,unsigned id){
 if(!tree)return 0;
 for(unsigned v=0;v<2;v++){
  A first=ptr(tree,v*0x18),last=ptr(tree,v*0x18+8);first=clean(first);last=clean(last);
  if(!first||last<first||((last-first)&7)||last-first>0x400)continue;
  for(A p=first;p<last;p+=8){A row=*(A*)p;if(row&&word(row,0)==id)return 1;}
 }
 return 0;
}
static A tech_db(A b){A gs=((A(*)(void))(b+0x1dcb3c))();return ptr(gs,0x168);}
/* 宣称后，招兵科技门槛 0x19d5a8 按新国家 Id 取到的科技行可能不在自己（开局国家）
 * 的科技树里，永远研究不到，兵种被永久锁住（例：62→974 瓦兰吉卫队/希腊火，
 * 817→976 拜重）。替换三处招兵门槛对 CCountryTech::Has(0x21ac74) 的调用：
 * 原判定为真照旧；国家身份未变（科技树就是当前国家的树）或该科技在自己树里，
 * 照旧按原判定；只有「宣称后、所需科技不在自己树里」时，改为自己的科技研究到
 * 该科技同一级(Lv)即视为满足。不改存档、不改科技树、不影响 AI（AI 不会宣称）。 */
/* 同级替代是否适用：宣称后（树不是按当前国家 Id 建的）且所需科技不在本国树里，
 * 返回该科技的 Lv(1..5)；否则 0。 */
extern int technology_claimed2928(A,A);
static int fallback_lv(A b,A tech,unsigned id){
 A c=ptr(tech,0),tree=ptr(tech,8),def=ptr(c,8),db=tech_db(b);
 if(!c||!tree||!def||!db)return 0;
 int claimed=technology_claimed2928(tech,b);
 if(!claimed||(claimed<0&&clean(((A(*)(A,unsigned))(b+0x199c88))(db,word(def,0)))==clean(tree)))return 0;
 if(tech_in_tree(tree,id))return 0;
 A row=((A(*)(A,unsigned))(b+0x199b54))(db,id);
 if(!row||word(row,0)!=id)return 0;
 int lv=(int)word(row,4);return lv>=1&&lv<=5?lv:0;
}
__attribute__((used)) unsigned recruit_tech_has_J(A tech,unsigned id){
 A b=ui_base50();
 if(((unsigned(*)(A,unsigned))(b+0x21ac74))(tech,id)&1)return 1;
 int lv=fallback_lv(b,tech,id);
 return lv&&(int)word(tech,0x4c)>=lv;
}
static unsigned troop_name(A b,char*s,unsigned n,unsigned cap,A row){
 if(!row)return add(s,n,cap,TX(b,"claims_j_troops_none","无","None"));
 char k[80];key(k,"unit_name_",word(row,0));A kn=kernel(b);
 const char*t=kn?((const char*(*)(A,const char*))(b+0x1de71c))(kn,k):0;
 if(t&&*t){unsigned i=0;while(k[i]&&k[i]==t[i])i++;if(k[i]!=t[i])return add(s,n,cap,t);}
 return put_num(s,n,cap,TX(b,"claims_j_unit_fallback","兵种 {1}","Unit {1}"),word(row,0),0);
}
/* 新兵种的说明：将领专属（不当作国家特色）；所需科技不在自己树里时按同级科技解锁。 */
static unsigned troop_note(A b,char*s,unsigned n,unsigned cap,A row,unsigned target,A tree){
 if(!row)return n;
 if(exclusive_general(b,word(row,0)))n=add(s,n,cap,TX(b,"claims_j_note_exclusive",cr_claims_j_note_exclusive_zh,cr_claims_j_note_exclusive_en));
 const unsigned *g=(const unsigned*)((A(*)(A,unsigned))(b+0x19d5a8))(row,target);
 if(g&&tree&&!tech_in_tree(tree,g[0])&&g[1]>=1&&g[1]<=5)n=put_num(s,n,cap,TX(b,"claims_j_note_tech",cr_claims_j_note_tech_zh,cr_claims_j_note_tech_en),g[1],0);
 return n;
}
#include "city_recruitment_roster2930.inc"
static int placeholder(unsigned id){return id==986||id==987||id==1000;}
static unsigned troops(A b,char*s,unsigned n,unsigned cap,unsigned current,unsigned target){
 A db=ptr(kernel(b),0x168);
 n=add(s,n,cap,"\n\n");n=add(s,n,cap,TX(b,"claims_j_troops_title",cr_claims_j_troops_title_zh,cr_claims_j_troops_title_en));n=add(s,n,cap,"\n");
 /* 986/987 是 Rogue 专用国家、1000 是占位，不算任何国家的特色，也不作宣称目标。 */
 const char*na=TX(b,"claims_j_troops_na",cr_claims_j_troops_na_zh,cr_claims_j_troops_na_en),*same=TX(b,"claims_j_troops_same",cr_claims_j_troops_same_zh,cr_claims_j_troops_same_en);
 if(placeholder(current)||placeholder(target)){n=add(s,n,cap,na);return add(s,n,cap,"\n");}
 if(!db||!real(b,target)||target==current){n=add(s,n,cap,same);return add(s,n,cap,"\n");}
 const char*change=TX(b,"claims_j_troops_change","{1} → {2}","{1} → {2}");
 A tree=ptr(ptr(country(b),0x18),8);
 unsigned shown_lines=0,more=0;
 for(unsigned kind=1;kind<=80;kind++){
  A now=troop(b,db,kind,current),then=troop(b,db,kind,target);
  if(now==then||(now&&then&&word(now,0)==word(then,0)))continue;
  if(shown_lines>=12){more++;continue;}
  char from[160],to[160];troop_name(b,from,0,sizeof(from),now);
  if(then)troop_name(b,to,0,sizeof(to),then);else add(to,0,sizeof(to),TX(b,"claims_j_troops_gone",cr_claims_j_troops_gone_zh,cr_claims_j_troops_gone_en));
  n=add(s,n,cap,"  ");n=put(s,n,cap,change,from,to);n=troop_note(b,s,n,cap,then,target,tree);n=add(s,n,cap,"\n");shown_lines++;
 }
 if(!shown_lines){n=add(s,n,cap,same);return add(s,n,cap,"\n");}
 if(more){n=add(s,n,cap,"  ");n=put_num(s,n,cap,TX(b,"claims_j_troops_more","另有 {1} 项变化","And {1} more"),more,0);n=add(s,n,cap,"\n");}
 n=add(s,n,cap,TX(b,"claims_j_troops_footer","实际能否招募仍看城市设施、城市等级和科技；已有部队不变。","Recruitment still depends on city facilities, city level and technology. Existing units are unchanged."));
 return add(s,n,cap,"\n");
}
static void render(A b){
 A f=form(b),w=find(b,f,"gbox_country_replace_window");if(!find(b,w,"claims176_detail"))return;
 A c=country(b);unsigned current=word(ptr(c,8),0),selected=*state(b,0x50),chosen=25,count=0,next=*state(b,0x74);
 unsigned *slots=state(b,0x100);char s[4096],id[80];unsigned n=0;
 for(unsigned i=0;i<25;i++)if(real(b,slots[i])){count++;if(slots[i]==selected)chosen=i;}
 /* Selecting a preview is not accepting a claim. Prefer the next effective
  * tier; undefined lower tiers are intentionally skipped by stock rules. */
 if(chosen==25&&count){
  for(unsigned i=0;i<25;i++)if(real(b,slots[i])&&i/5+1==next){chosen=i;break;}
  if(chosen==25)for(unsigned i=0;i<25;i++)if(slots[i]==current){chosen=i;break;}
  if(chosen==25)for(unsigned i=0;i<25;i++)if(real(b,slots[i])){chosen=i;break;}
  *state(b,0x50)=selected=slots[chosen];*state(b,0x54)=chosen/5+1;
 }
 n=add(s,n,sizeof(s),"当前国家：");n=add(s,n,sizeof(s),name(b,current));
 n=add(s,n,sizeof(s),"　城市：");n=num(s,n,sizeof(s),c?((unsigned(*)(A))(b+0x16f59fc))(c):0);
 label(b,w,"claims176_current",s);
 label(b,w,"claims176_help",extended(b)?"本战局已开放国家切换；选择目标查看条件与消耗。":"达成条件后更换当前战局的国家身份；点击目标查看条件与用途。");
 label(b,w,"claims176_routes_title",extended(b)?"可切换国家":"宣称路线");
 show(b,find(b,w,"gbox_country_replace_paging"),extended(b));
 if(extended(b)){n=num(s,0,sizeof(s),*(unsigned*)(b+0x16df008)+1);n=add(s,n,sizeof(s)," / ");num(s,n,sizeof(s),(*(unsigned*)(b+0x16b2000)+24)/25);label(b,w,"claims176_page",s);}
 show(b,find(b,w,"claims176_empty"),!count);show(b,find(b,w,"claims176_routes_scroll"),count!=0);
 unsigned position=0;
 for(unsigned i=0;i<25;i++){
  key(id,"country_replace_item_",i);A card=find(b,w,id);show(b,card,real(b,slots[i]));if(!real(b,slots[i]))continue;
  key(id,"lbl_country_replace_item_",i);label(b,card,id,name(b,slots[i]));
  n=0;if(!extended(b)){n=add(s,n,sizeof(s),"第 ");n=num(s,n,sizeof(s),i/5+1);n=add(s,n,sizeof(s)," 档 · ");}n=add(s,n,sizeof(s),brief(status(b,i)));
  key(id,"claims176_state_",i);label(b,card,id,s);
  key(id,"sel_country_replace_item_",i);show(b,find(b,card,id),i==chosen);
  for(unsigned j=0;j<3;j++){key(id,old_prefix(j),i);show(b,find(b,card,id),0);}position++;
 }
 n=0;
 if(!count){
  n=add(s,n,sizeof(s),TX(b,"kb_claims176_empty",
   "本时代该国家没有可用的宣称路线。\n\n国家宣称是在王国会战中，达成条件后更换国家身份。这里不领取总部奖励。\n\n你可以继续使用当前国家的兵种与科技推进征服。\n\n当前资源\n",
   "No claim routes are available for this country in this era.\n\nA national claim changes your country's identity in Kingdoms at War once its conditions are met. No HQ rewards are collected here.\n\nYou can keep pressing your conquest with your current country's units and technology.\n\nCurrent resources\n"));
  unsigned funcs[3]={0x1fd154,0x1fd168,0x1fd17c};
  for(unsigned i=0;i<3;i++){n=add(s,n,sizeof(s),metric_name(i));n=add(s,n,sizeof(s),"  ");n=num(s,n,sizeof(s),c?((unsigned(*)(A))(b+funcs[i]))(c):0);n=add(s,n,sizeof(s),"\n");}
 }else{
  n=add(s,n,sizeof(s),name(b,selected));n=add(s,n,sizeof(s),"\n");n=add(s,n,sizeof(s),reason(status(b,chosen)));n=add(s,n,sizeof(s),"\n\n宣称条件 · 当前 / 需要\n");
  unsigned funcs[3]={0x1fd154,0x1fd168,0x1fd17c};
  for(unsigned i=0;i<5;i++){
   unsigned have=c?(i<3?((unsigned(*)(A))(b+funcs[i]))(c):i==3?((unsigned(*)(unsigned))(b+0xdcc000))(word(c,0)):((unsigned(*)(A))(b+0x16f59fc))(c)):0;
   unsigned need=claim_need2913(b,selected,i);metric(b,s,&n,sizeof(s),metric_name(i),have,need);
  }
  n=claim_details2913(b,s,n,sizeof(s),selected);
  n=add(s,n,sizeof(s),"\n用途与变化\n");n=add(s,n,sizeof(s),TX(b,"claims_j_usage","更换为目标国家的国号、旗帜和兵种表：之后在城市新招募的部队按目标国家的特色兵种。城市与现有部队继续保留。","Adopts the target country's name, flag and unit roster: units newly recruited in cities use the target country's unique units. Cities and existing units are kept."));
 /* Keep the final UTF-8 punctuation separate from the blank-line bytes:
  * the aligned suffix otherwise resembles an unrelocated state pointer in
  * the conservative binary relocation scan. The displayed text is exact. */
 n=add(s,n,sizeof(s),"\n\n宣称本身不赠送将领、资源或总部奖励。上方经济、工业、文化和外交点是一次性消耗；城市数量是条件，不会扣除。");
 n=add(s,n,sizeof(s),"\n\n");
  n=add(s,n,sizeof(s),extended(b)?"本战局已开放国家切换，不要求依次完成档位。":"依次完成已有的档位，推进本国的宣称路线；没有目标的档位自动跳过。");
  n=troops(b,s,n,sizeof(s),current,selected);
 }
 label(b,w,"claims176_detail",s);
 show(b,find(b,w,"gbox_country_req_detail"),1);
 show(b,find(b,w,"btn_country_replace_confirm"),chosen<25&&status(b,chosen)==0);
 if(!count)label(b,w,"claims176_feedback","此国家暂无宣称路线；关闭后继续征服。");
 else label(b,w,"claims176_feedback",reason(status(b,chosen)));
}
__attribute__((used)) void claims_detail176(void){claims_detail_stock176();A b=ui_base50();render(b);A scroll=find(b,form(b),"claims176_detail_scroll");if(scroll)((void(*)(A,int,int,int))(b+0x2ee30c))(scroll,1,1,0);}
static void confirm(A k,A e,A scene){
 (void)k;(void)e;A b=ui_base50();if(!scene||ptr(scene,0x2e0)!=owner(b)||!shown(find(b,form(b),"gbox_country_replace_v1")))return;
 unsigned target=*state(b,0x50);for(unsigned i=0;i<25;i++)if(state(b,0x100)[i]==target){
  if(status(b,i)==0){extern void claims_apply176(A,unsigned);claims_apply176(0,i);}else render(b);return;
 }
}
__attribute__((used)) void claims_open176(A k,A e,A scene){
 claims_open_stock176(k,e,scene);A b=ui_base50();
 if(scene&&ptr(scene,0x2e0)==owner(b))((void(*)(A,unsigned,const char*,A))(b+0x1e5ba0))(scene,0,"btn_country_replace_confirm",(A)&confirm);
 render(b);
}
__attribute__((used)) void claims_apply176(A first,unsigned slot){
 A b=ui_base50();unsigned before=word(ptr(country(b),8),0),target=slot<25?state(b,0x100)[slot]:0;
 if(slot>=25||status(b,slot)!=0){render(b);return;}
 const ClaimRoute2913*r=claim_route2913(b,target);unsigned saved[5];
 /* Target 273 also has an old, intentionally free 828 route. Stage only these
  * exact-route costs for the synchronous stock check/debit/transition call;
  * restore every word before returning or rendering the outer result. No new
  * receipt, delayed debit, save field or permanent global requirement is added. */
 if(r)for(unsigned i=0;i<5;i++){unsigned*p=(unsigned*)(b+claim_need_offsets2913[i]+target*4);saved[i]=*p;*p=r->need[i];}
 claims_apply_stock176(first,slot);
 if(r)for(unsigned i=0;i<5;i++)*(unsigned*)(b+claim_need_offsets2913[i]+target*4)=saved[i];
 render(b);unsigned after=word(ptr(country(b),8),0);
 A w=find(b,form(b),"gbox_country_replace_window");char s[256];
 if(after==target&&after!=before){unsigned n=add(s,0,sizeof(s),"宣称成功：");add(s,n,sizeof(s),name(b,target));label(b,w,"claims176_feedback",s);}
 else label(b,w,"claims176_feedback","宣称未完成。条件或战局状态已变化，请检查当前进度后重试。");
}
static int rect(A b,A p,float x,float y,float w,float h){
 if(!p)return 0;A q=clean(p);if(*(float*)(q+0x5c)==x&&*(float*)(q+0x60)==y&&*(float*)(q+0x3c)==w&&*(float*)(q+0x40)==h)return 0;
 const float m[4]={x,y,0,0};((void(*)(A,const float*))(b+0x2e4e64))(p,m);((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);return 1;
}
static const char*str(A p){p=clean(p);return *(unsigned char*)p&1?(const char*)clean(*(A*)(p+16)):(const char*)(p+1);}
static float inset(float f){return f>=0.f&&f<2048.f?f:0.f;}
__attribute__((used)) int claims_fit176(A root,A b){
 extern int city_recruit_stock_fit2930(A,A);
 if(city_recruit_stock_fit2930(root,b))return 1;
 if(!root)return 0;const char*rid=str(clean(root)+0xd0),*expected="form_battle";unsigned j=0;
 while(rid[j]&&rid[j]==expected[j])j++;if(rid[j]!=expected[j])return 0;
 A panel=find(b,root,"gbox_country_replace_v1"),w=find(b,panel,"gbox_country_replace_window");if(!shown(panel)||!find(b,w,"claims176_detail"))return 0;
 A k=((A(*)(void))(b+0x1dcb3c))();float rw=k?(float)word(k,0x68):*(float*)(clean(root)+0x8d),rh=k?(float)word(k,0x6c):*(float*)(clean(root)+0x91);
 if(!(rw>400&&rh>240))return 0;
 float l=k?inset(*(float*)(clean(k)+0x70)):0,t=k?inset(*(float*)(clean(k)+0x74)):0,r=k?inset(*(float*)(clean(k)+0x78)):0,bt=k?inset(*(float*)(clean(k)+0x7c)):0;
 float aw=rw-l-r-32,ah=rh-t-bt-32,width=aw,height=ah;if(width>1280)width=1280;if(height>760)height=760;
 if(width<400||height<360)return 0;
 int narrow=width<800&&height>=600;
 float left=narrow?width-52:(width-72)*.34f,right=narrow?width-52:width-left-72;
 float left_top=narrow?174:140,left_body=narrow?176:height-218;
 float right_top=narrow?366:140,right_body=narrow?height-444:height-218;int changed=0;
 changed|=rect(b,w,l+16+(aw-width)*.5f,t+16+(ah-height)*.5f,width,height);
 changed|=rect(b,find(b,w,"claims176_title"),26,18,width-180,38);
 changed|=rect(b,find(b,w,"claims176_current"),26,60,width-52,narrow?50:34);
 changed|=rect(b,find(b,w,"claims176_help"),26,narrow?112:96,width-52,narrow?50:34);
 changed|=rect(b,find(b,w,"claims176_left"),26,left_top,left,left_body);
 changed|=rect(b,find(b,w,"claims176_routes_title"),14,8,left-28,32);
 changed|=rect(b,find(b,w,"claims176_empty"),18,48,left-36,left_body-58);
 changed|=rect(b,find(b,w,"claims176_routes_scroll"),10,48,left-20,left_body-58-(extended(b)?52:0));
 changed|=rect(b,find(b,w,"gbox_country_replace_paging"),10,left_body-52,left-20,44);
 changed|=rect(b,find(b,w,"gbox_country_req_detail"),narrow?26:46+left,right_top,right,right_body);
 changed|=rect(b,find(b,w,"claims176_detail_title"),18,8,right-36,34);
 changed|=rect(b,find(b,w,"btn_country_replace_close"),width-138,18,112,42);
 changed|=rect(b,find(b,w,"btn_country_replace_confirm"),width-220,height-60,194,42);
 changed|=rect(b,find(b,w,"claims176_feedback"),26,height-62,width-272,46);
 A content=find(b,w,"claims176_routes_content");unsigned pos=0;char id[80];
 for(unsigned i=0;i<25;i++){key(id,"country_replace_item_",i);A card=find(b,content,id);if(shown(card))changed|=rect(b,card,0,(float)(pos++*108),left-20,100);}
 changed|=rect(b,content,0,0,left-20,pos?(float)(pos*108-8):1);
 A detail=find(b,w,"claims176_detail");const char*s=str(clean(detail)+0x180);unsigned columns=(unsigned)((right-36)/11.f);if(columns<12)columns=12;
 changed|=rect(b,detail,0,0,right-36,(float)(measure(s,columns)*30+16));return changed;
}

/* J ②：招兵界面锁定提示(0x2b7974 里 0x2b7d3c 处设置 lbl_lock 文字的 BL)。
 * 入口 lock_text_entry_J(claims176.S) 补上 x2=兵种行(x19)、x3=界面对象([sp,#0x20])。
 * 触发同级替代时，改为「本国科技树第 N 级」的科技名（两列都列出，用 " / " 隔开）；
 * 不触发时原样设置原文字。 */
/* 宽度估算：Noto 字体 font_text_2 18 号的 ASCII 步进（1/8 像素，由 rJ/lock_width.py 从
 * noto_tw.otf / noto_en.otf 生成），非 ASCII 一律按 1em(18)。与 PIL 实测相差 ≤2 像素。 */
static const unsigned char adv_tw[95]={36,51,64,88,84,140,116,33,57,57,70,87,48,53,48,57,84,84,84,84,84,84,84,84,84,84,48,48,87,87,87,68,139,107,102,101,114,96,93,109,125,61,62,110,93,144,117,113,97,113,108,85,100,118,106,157,104,101,90,53,57,53,87,85,64,84,96,81,94,82,58,85,98,50,48,93,50,145,98,89,96,92,72,72,56,97,83,125,86,84,74,55,42,55,87};
static const unsigned char adv_en[95]={38,52,68,80,80,130,112,38,55,55,72,80,40,45,40,42,80,80,80,80,80,80,80,80,80,80,43,43,80,80,80,75,133,106,96,93,108,92,88,108,116,56,55,104,92,136,112,111,90,111,99,82,92,106,99,152,102,96,92,57,42,57,80,66,45,84,92,74,92,80,57,80,94,49,47,89,48,140,95,86,91,92,72,68,56,94,86,124,89,83,75,63,80,63,80};
#define LOCK_LIMIT8 (388u*8u)
static unsigned lock_width8(const char*s,int en){
 unsigned w=0;const unsigned char*p=(const unsigned char*)s;
 while(*p){unsigned c=*p++;
  if(c<0x80){if(c>=32&&c<127)w+=(en?adv_en:adv_tw)[c-32];}
  else{w+=144;while((*p&0xc0)==0x80)p++;}
 }
 return w;
}
static unsigned tech_name(A b,A kn,char*s,unsigned n,unsigned cap,A row){
 char k[48];key(k,"country_tech_name_",word(row,0));const char*t=lookup_k(b,kn,k);
 if(t)return add(s,n,cap,t);
 return put_num(s,n,cap,tx_k(b,kn,"claims_j_tech_fallback","科技 {1}","Tech {1}"),word(row,0),0);
}
__attribute__((used)) void lock_text_J(A label,const char*orig,A unit,A scene){
 A b=ui_base50(),c=ptr(scene,0x2a8),tech=ptr(c,0x18),def=ptr(c,8),kn=ptr(scene,8);int lv=0;
 if(unit&&c&&tech&&def){const unsigned*g=(const unsigned*)((A(*)(A,unsigned))(b+0x19d5a8))(unit,word(def,0));if(g)lv=fallback_lv(b,tech,g[0]);}
 if(!lv){text(b,label,orig);return;}
 A tree=ptr(tech,8);char one[2][128],names[256];unsigned m=0,found=0;names[0]=0;
 for(unsigned v=0;v<2;v++){
  A first=clean(ptr(tree,v*0x18)),last=clean(ptr(tree,v*0x18+8));
  if(!first||last<first||((last-first)&7)||last-first>0x400)continue;
  A at=first+(A)(lv-1)*8;if(at>=last)continue;A row=*(A*)at;if(!row)continue;
  one[found][0]=0;tech_name(b,kn,one[found],0,sizeof(one[0]),row);
  if(found)m=add(names,m,sizeof(names)," / ");m=add(names,m,sizeof(names),one[found]);found++;
 }
 if(!found)m=add(names,m,sizeof(names),"—");
 const char*f=tx_k(b,kn,"claims_j_lock_tech",cr_claims_j_lock_tech_zh,cr_claims_j_lock_tech_en);
 int en=english_k(b,kn);char out[512];put_num(out,0,sizeof(out),f,(unsigned)lv,names);
 /* lbl_lock：font_text_2、单行（无 breakwords/adaptive/clipped），超出不缩放也不截断，
  * 会画出 group_lock(460) 之外。可用宽约 390。超宽时先只留较短的一个科技名（两列任一
  * 都满足），仍超宽就只留级数（定稿句式在 {2} 前截断，去掉末尾冒号和空格）。 */
 if(found==2&&lock_width8(out,en)>LOCK_LIMIT8){
  unsigned k=lock_width8(one[1],en)<lock_width8(one[0],en);
  put_num(out,0,sizeof(out),f,(unsigned)lv,one[k]);
 }
 if(lock_width8(out,en)>LOCK_LIMIT8){
  char cut[160];unsigned i=0;
  while(f[i]&&i+1<sizeof(cut)&&!(f[i]=='{'&&f[i+1]=='2'&&f[i+2]=='}')){cut[i]=f[i];i++;}
  for(;;){
   if(i&&(cut[i-1]==' '||cut[i-1]==':'))i--;
   else if(i>=3&&(unsigned char)cut[i-3]==0xef&&(unsigned char)cut[i-2]==0xbc&&(unsigned char)cut[i-1]==0x9a)i-=3;
   else break;
  }
  cut[i]=0;put_num(out,0,sizeof(out),cut,(unsigned)lv,0);
 }
 text(b,label,out[0]?out:orig);
}
