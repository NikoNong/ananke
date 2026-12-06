/* J5：科技树某一列不满 5 格时，原版按级下标直接取格，会读到 vector 末尾之后。
 *
 * 实例：976 格鲁吉亚在 BattleAge 2 的树第 1 列只有 4 格（4237 只在年代 1 出现）；r147 的
 * CountryTechSettings 按 0x18b0c0 载入后，年代 2 共 390 个国家、年代 0/1 有 791 的某一列
 * 少于 5 格（夹具扫描见 J_说明.md）。原版里会读到这一格的全部地方（静态扫描，未上机）：
 *   0x21a43c 存档：每个已完成级比对第 1/2 列同下标的格          -> tech_save_J（唯一调用 0x1fd094）
 *   0x21a7bc 某级状态（已完成/研究中是哪一列）                  -> tech_status_J（调用 0x28e7a8/0x28ebf8/0x28ec14/0x28ec2c/0x28ec48）
 *   0x21aa04 能否开始研究某科技（比对下一级两格）               -> tech_can_J（调用 0x203818/0x204a50/0x21ab5c/0x28e604/0x28f3cc）
 *   0x28e834 科技界面标题：正在研究的那格是否第 1 列（内联）    -> tree_s4_J
 *   0x28ec78 科技界面：下一级的条件值 +0x50（内联）             -> tree_s5_J
 *   0x28ed8c/0x28edbc 科技界面画每一级的两格（内联，1..5 级都画）-> tree_s6a_J/tree_s6b_J + tech_cell_render_J
 *   0x2ba084 主界面科技提示：下一级的条件值（内联）             -> tree_s7_J
 *   0x21a5f4 读档：J4 的 tech_load_J 已先夹紧记录。
 *
 * 处理：超出该列范围的格按原版「对不上格」处理——
 *   比对 Id 的地方（存档、某级状态、能否研究、标题）：当作一个与任何科技都不相等的空格，
 *     存档写 0 / 状态返回另一列或 0 / 不能研究，和原版遇到「两列都不是」时完全一样；
 *   只取这一级条件值的地方（0x28ec78、0x2ba084）：取同级另一列那格（与 J4 读档「移到同级另一列」一致），
 *     两列都没有时条件永不满足；
 *   画格子的地方：这一格不画并隐藏，同一棵树里有效的格照原版画。
 * 两列都满 5 格（含更长的列）时，所有包装都直接调用原函数、所有内联桩返回原版读到的同一个值，
 * 行为与原版逐字节一致。不改数据表、不改存档格式（仍是 CWS1 v117）；
 * 不碰 0x1af614 campaign_load63、engine161.c、campaign63.c。 */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
#include "technology2928.h"
typedef unsigned long A;

/* 「对不上格」的空行：Id=INT_MIN（真实科技 Id 都是正数），+0x50 条件值=INT_MAX。 */
__attribute__((used,aligned(16))) const int none_row_J[0x40]={(int)0x80000000,[0x50/4]=0x7fffffff};

static A cl(A p){return p&0x00fffffffffffffful;}
static unsigned colen(A tree,unsigned c){
 A f=cl(*(A*)(cl(tree)+c*0x18)),l=cl(*(A*)(cl(tree)+c*0x18+8));
 if(!f||l<f||((l-f)&7)||l-f>0x8000)return 0; return (unsigned)((l-f)>>3);
}
static int short_tree(A tech){
 A tree=tech?*(A*)(cl(tech)+8):0;
 return tree&&(colen(tree,0)<5||colen(tree,1)<5);
}

/* 只读视图：科技对象拷贝（0x59 字节，原版对象到 +0x58）+ 两列各补到 5 格的树，补的格指向空行。
 * 原函数 0x21a43c/0x21a7bc/0x21aa04 对科技对象只读，所以用拷贝调用结果相同。 */
typedef struct{unsigned char tech[0x60];A tree[6];A cells[10];}View;
static A view(A tech,View*v){
 if(!short_tree(tech))return tech;
 A t=cl(tech),tree=cl(*(A*)(t+8));
 for(unsigned i=0;i<0x59;i++)v->tech[i]=((const unsigned char*)t)[i];
 for(unsigned c=0;c<2;c++){
  unsigned n=colen(tree,c);
  if(n>=5){for(unsigned k=0;k<3;k++)v->tree[c*3+k]=*(A*)(tree+c*0x18+k*8);continue;}
  A f=cl(*(A*)(tree+c*0x18));
  for(unsigned i=0;i<5;i++)v->cells[c*5+i]=i<n?((A*)f)[i]:(A)none_row_J;
  v->tree[c*3]=(A)&v->cells[c*5];v->tree[c*3+1]=v->tree[c*3+2]=(A)&v->cells[c*5+5];
 }
 *(A*)(v->tech+8)=(A)v->tree;
 return (A)v->tech;
}

__attribute__((used)) void tech_save_J(A tech,A rec){
 View v; ((void(*)(A,A))(ui_base50()+0x21a43c))(view(tech,&v),rec);
}
__attribute__((used)) int tech_status_J(A tech,int lv){
 View v; return ((int(*)(A,int))(ui_base50()+0x21a7bc))(view(tech,&v),lv);
}
__attribute__((used)) int tech_can_J(A tech,int id){
 View v; return ((int(*)(A,int))(ui_base50()+0x21aa04))(view(tech,&v),id);
}

/* 0x28ed90/0x28edc0 的 BL 0x28eef4(界面, 格控件, 科技行, 状态) 改到这里。
 * 行=0（这一格超出该列）：隐藏格控件，不画。树有短列时，有效的格先确保可见（同一控件以前被隐藏过的情况）。
 * 树两列都满时直接调用原函数，与原版一致。 */
__attribute__((used)) void tech_cell_render_J(A scene,A cell,A row,int state){
 A b=ui_base50(); void(*vis)(A,int)=(void(*)(A,int))(b+0x2e5740);
 A tech=scene?*(A*)(cl(scene)+0x278):0;
 if(!row){if(cell)vis(cell,0);return;}
 if(cell&&short_tree(tech))vis(cell,1);
 ((void(*)(A,A,A,int))(b+0x28eef4))(scene,cell,row,state);
 technology_node2928(scene,cell,row,b);
}

#include "receipts92.h"
#include "undo178.h"
extern const char *crownless_text92(const char*,A);
static A tech_pointer2925(A object,unsigned offset){
 return object?cl(*(A*)(cl(object)+offset)):0;
}
/* Only a completed final tier can be withdrawn: remaining tiers keep their
 * original prerequisites. Call repeatedly to reset an entire tree. */
static int resettable2925(A scene,A row,A b){
 A tech=tech_pointer2925(scene,0x278),country=tech_pointer2925(scene,0x270);
 row=cl(row);
 if(!tech||!country||!row||tech_pointer2925(tech,0)!=country||
    tech_pointer2925(country,0x18)!=tech||*(unsigned char*)(country+0x138))return 0;
 int level=*(int*)(tech+0x4c);
 if(level<1||level>5||*(int*)(tech+0x54)!=0||*(int*)(row+4)!=level||
    tech_pointer2925(tech,0x10+8*(level-1))!=row)return 0;
 A kernel=((A(*)(void))(b+0x1dcb3c))();
 A world=kernel?cl(((A(*)(A,const char*))(b+0x1dd674))(kernel,"Battle")):0;
 A map=tech_pointer2925(world,0x288),manager=tech_pointer2925(world,0x290);
 Receipts92 *journal=(void*)(b+JL_RECEIPTS92);
 return world&&*(int*)(world+0x1f4)==2&&!*(unsigned char*)(world+0x254)&&
        map&&map==tech_pointer2925(country,0x3e0)&&manager&&
        cl(((A(*)(A))(b+0x1b7578))(manager))==country&&
        cl(((A(*)(A))(b+0x1b74dc))(manager))==country&&
        !journal->loading&&!journal->activeToken&&!undo_in_progress178(b);
}
__attribute__((used)) void tech_detail_reset2925(A scene,A row,int status){
 A b=ui_base50();
 ((void(*)(A,A,int))(b+0x28f184))(scene,row,status);
 technology_detail2928(scene,row,b);
 A panel=tech_pointer2925(scene,0x290);if(!panel)return;
 A button=cl(((A(*)(A,const char*))(b+0x2e5118))(panel,"btn_research"));
 /* Both shipped form_country_tech variants give this button one Label child. */
 A caption=tech_pointer2925(button,0x120);
 if(!caption)return;
 int resetting=resettable2925(scene,row,b);
 const char *text=resetting?(*(unsigned char*)(b+JL_PLATE_LANG110)==2?"Undo tier":"撤回本级"):
                            (*(unsigned char*)(b+JL_PLATE_LANG110)==2?"Research":"研究");
 if(text)((void(*)(A,const char*))(b+0x2eb5b4))(caption,text);
 if(!resetting)return;
 A complete=cl(((A(*)(A,const char*))(b+0x2e5118))(panel,"img_complete"));
 if(complete)((void(*)(A,int))(b+0x2e5740))(complete,0);
 ((void(*)(A,int))(b+0x2e5740))(button,1);
 A methods=tech_pointer2925(button,0),enable=tech_pointer2925(methods,0xb0);
 if(enable)((void(*)(A,int))enable)(button,1);
}
__attribute__((used)) int tech_handle_reset2925(A kernel,A sender,A scene){
 A b=ui_base50(),selected=tech_pointer2925(scene,0x2a0),row=tech_pointer2925(selected,0x1a0);
 if(!resettable2925(scene,row,b))return 0;
 A tech=tech_pointer2925(scene,0x278);
 int level=*(int*)(tech+0x4c);
 undo_irreversible178(b,32);
 *(A*)(tech+0x10+8*(level-1))=0;
 *(int*)(tech+0x4c)=level-1;
 *(int*)(tech+0x50)=0;
 *(unsigned char*)(tech+0x58)=1;
 /* Original completion publishes this level array. The normal buff getter and
  * save routine read only its current prefix. No resources are credited. */
 A form=tech_pointer2925(scene,0x60);
 if(form)((void(*)(A))(b+0x2e7e00))(form);
 ((void(*)(A))(b+0x28e898))(scene);
 selected=tech_pointer2925(scene,0x2a0);
 if(selected)((void(*)(A,A))(b+0x28e99c))(scene,selected);
 (void)sender;(void)kernel;
 return 1;
}
