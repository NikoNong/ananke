/* Included after the current-row, label and income-chip helpers in kb2912.c. */
#include "victories2928.h"
#pragma clang section rodata=".rodata147"
#include "picker-actors.h"
#pragma clang section rodata=".rodata2913"

__attribute__((used,noinline)) int kb2928_menu_actor(U era,U row_id){
 return victory_actor_for_row2928(era,row_id);
}
static int picker_actor2928(const Kb2912 *state,const KbCountry *row){
 const KbCountryPicker2913 *p=&state->picker;
 if(p->era==row->conquest_id&&p->victory_row2928==row->row_id&&p->victory_actor_plus2928)
  return (int)p->victory_actor_plus2928-1;
 return kb2928_menu_actor(row->conquest_id,row->row_id);
}
static void picker_default_actor2928(Kb2912 *s){
 s->picker.victory_actor_plus2928=0;
 s->picker.victory_row2928=0;
}
static void fill_ops(A f,const KbCountry *row,int previous,A b){
 A box=cty_node(f,"kb2912_cty_ops",previous,b);
 if(!row){visible(box,0,b);return;}
 int en=*(const unsigned char*)(b+JL_PLATE_LANG110)==2;
 int playable=!(row->flags&START_BLOCKED);
 faction_ops_ensure(b);
 char key[64],id[40],title[64],blurb[192],rule_title[128];
 keynum(key,sizeof(key),"country_",row->country_id);
 const char *country_name=dict_ok(b,key);
 unsigned arch=faction_ops_ui_copy(row->country_id,country_name?country_name:"",1,id,sizeof(id),title,sizeof(title),blurb,sizeof(blurb));
 rule_title[0]=0;
 int has_rule=faction_ops_details_ui_copy(row->conquest_id,row->country_id,rule_title,sizeof(rule_title),0,0)&&*rule_title;
 if(!arch&&!playable&&!has_rule){visible(box,0,b);return;}

 const char *name=has_rule?rule_title:0;
 if(!name&&arch){
  U at=append(key,0,sizeof(key),"mod5_ops_name_");append(key,at,sizeof(key),id);
  name=dict_ok(b,key);if(!name||!*name)name=title;
 }
 if(!name||!*name)name=en?"View conditions":"查看条件";
 const char *action;
 if(playable)action=has_rule?(en?"Goals & faction  ›":"目标与派系  ›"):(en?"Victory goals  ›":"胜利目标  ›");
 else if(has_rule)action=en?"Faction details  ›":"派系详情  ›";
 else{action=dict_ok(b,"mod5_ops_kind");if(!action||!*action)action=en?"Faction traits":"派系特性";}
 A name_node=cty_node(f,"kb2912_cty_ops_name",previous,b),kind=cty_node(f,"kb2912_cty_ops_kind",previous,b);
 A icon=cty_node(f,"kb2912_cty_ops_icon",previous,b);
 text_raw(name_node,name,b);text_raw(kind,action,b);
 set_tex(icon,"image/crownless/kb2912/ui/mod5_ops_scales.webp",b);
 if(box)((void(*)(A,int))(b+0x2e5878))(box,(playable||has_rule)&&!previous);
 for(U i=0;i<3;i++){
  char cid[40],chip[48];
  keynum(cid,sizeof(cid),"kb2912_cty_ops_chip_",i);A chip_box=cty_node(f,cid,previous,b);
  keynum(cid,sizeof(cid),"kb2912_cty_ops_chip_lbl_",i);A label=cty_node(f,cid,previous,b);
  keynum(cid,sizeof(cid),"kb2912_cty_ops_chip_icon_",i);A chip_icon=cty_node(f,cid,previous,b);
  if(arch){
   const char *key=i==0?"mod5_ops_lab_eco":i==1?"mod5_ops_lab_mat":"mod5_ops_lab_cul";
   const char *resource=dict_ok(b,key);
   if(!resource||!*resource)resource=i==0?(en?"Eco":"经济"):i==1?(en?"Sup":"物资"):(en?"Cul":"文化");
   fmt_produce_chip(chip,sizeof(chip),resource,faction_ops_produce_q(arch,i));text_raw(label,chip,b);
  }
  visible(chip_box,arch!=0,b);visible(label,arch!=0,b);visible(chip_icon,arch!=0,b);
 }
 visible(box,1,b);visible(name_node,1,b);visible(kind,1,b);visible(icon,1,b);
}

/* Return a process-stable route title or the caller's localized rule-title buffer.
 * The objective body is formatted by the same code as the live battle list. */
static const char *picker_details2928(Kb2912 *state,const KbCountry *row,int en,
                                     const char **heading,char *rule_title,U title_cap,char *body,U cap){
 char rules[4096];rules[0]=rule_title[0]=body[0]=0;
 int has_rule=faction_ops_details_ui_copy(row->conquest_id,row->country_id,rule_title,title_cap,rules,sizeof(rules));
 if(row->flags&START_BLOCKED){
  if(!has_rule)return 0;
  *heading=en?"Faction details":"派系详情";append(body,0,cap,rules);return rule_title;
 }
 *heading=has_rule?(en?"Victory goals & faction":"胜利目标与派系"):(en?"Victory goals":"胜利目标");
 VictoryProgress2928 view;
 int actor=picker_actor2928(state,row);
 const char *title=en?"Conquest victory":"征服胜利";
 U n=0;
 if(victory_lookup2928(row->conquest_id,actor,row->country_id,&view)){
  title=view.title[en!=0];
  victory_format2928(&view,en,1,0,128,body,cap);
  while(n+1<cap&&body[n])n++;
  if(n&&body[n-1]!='\n')n=append(body,n,cap,"\n");
  n=append(body,n,cap,en?"Nearby-city milestones never settle the campaign. Meet every military condition and hold for six own turns, or complete an available national declaration with every listed core and military requirement. Then choose settlement or continue.":"附近城镇只是阶段目标。满足全部军事条件并连续稳固六个本人回合，或完成可用国家宣称并满足全部核心领土与军事要求，才能选择结算；也可以继续战役。");
 }else n=append(body,0,cap,en?"Win by meeting this scenario's original conquest conditions.":"完成本剧本原有的征服条件即可获胜。");
 if(has_rule){
  n=append(body,n,cap,"\n\n");
  n=append(body,n,cap,en?"Faction rules · ":"派系机制 · ");
  n=append(body,n,cap,rule_title);n=append(body,n,cap,"\n");append(body,n,cap,rules);
 }
 return title;
}
