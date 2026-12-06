/* J：宣称后读档时科技树的两处修正。只挂在 CCountry 读档里唯一一处
 * CCountryTech::Load(0x21a5f4) 调用（0x1fd310），存档格式不变（CWS1 v117）。
 *
 * 读档时 0x21a3e0 已按记录里的（宣称后）国家 Id 取科技树，0x21a5f4 再把记录里
 * 每级的「左/右」(1/2) 按位置套到这棵树上：
 * 1. 原代码不查列长。目标树某列比开局树短时（时代 2：817→976 第 1 列、300→979
 *    第 2 列只有 4 级），第 5 级会读到该列向量末尾之外。这里先在记录副本上把超出
 *    该列长度的选择改到同一级的另一列；两列都没有这一级时记为空。原代码只读范围内。
 * 2. 读档时正在研究的科技(+0x50)仍是开局国家树里的 Id，研究完成后填进该级的是一行
 *    不在当前树里的科技；下次存档 0x21a43c 只能按当前树记左/右，记不下，再读档该级
 *    变空，效果丢失（级数保留）。这里在读档后把它换成当前树同一级、同一列的科技
 *    （与其余各级「按位置套」的规则一致），进度和剩余回合不变。
 * 树与当前国家一致（未宣称、AI、普通读档）时两步都不改任何东西。 */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
#include "technology2928.h"
typedef unsigned long A;
static A cl(A p){return p&0x00fffffffffffffful;}
static unsigned colen(A tree,unsigned c){
 A f=cl(*(A*)(cl(tree)+c*0x18)),l=cl(*(A*)(cl(tree)+c*0x18+8));
 if(!f||l<f||((l-f)&7)||l-f>0x400)return 0;
 return (unsigned)((l-f)>>3);
}
static int cell(A tree,unsigned c,unsigned i){
 if(i>=colen(tree,c))return 0;
 A row=((A*)cl(*(A*)(cl(tree)+c*0x18)))[i];
 return row?*(int*)cl(row):0;
}
/* 科技 x 在它所在的树里位于第 lv 级的哪一列（各国的树共用科技行，列号由载入时
 * 每行的顺序决定，与国家无关）。遍历科技树表 db+0x1358(unordered_map) 的节点。 */
static int column_of(A db,int x,unsigned lv){
 int any=-1;
 for(A n=cl(*(A*)(cl(db)+0x1368)),k=0;n&&k<100000;n=cl(*(A*)n),k++){
  A t=*(A*)(n+0x18);if(!t)continue;
  for(unsigned c=0;c<2;c++){
   if(cell(t,c,lv)==x)return (int)c;
   if(any<0)for(unsigned i=0;i<5;i++)if(cell(t,c,i)==x){any=(int)c;break;}
  }
 }
 return any;
}
__attribute__((used)) void tech_load_J(A tech,const unsigned char*rec){
 A b=ui_base50();
 void(*load)(A,const void*)=(void(*)(A,const void*))(b+0x21a5f4);
 technology_restore2928(tech,b);
 A tree=tech?*(A*)(cl(tech)+8):0;
 if(!tree||!rec){load(tech,rec);return;}
 unsigned char r[0x28];
 __builtin_memcpy(r,rec,sizeof r);
 for(unsigned i=0;i<5;i++){
  short*s=(short*)(r+0xc+2*i);
  if(*s!=1&&*s!=2)continue;
  unsigned c=(unsigned)*s-1;
  if(i<colen(tree,c))continue;
  *s=i<colen(tree,1-c)?(short)(2-c):0;
 }
 load(tech,r);
 A t=cl(tech);
 int done=*(int*)(t+0x4c),x=*(int*)(t+0x50);
 if(done<0||done>=5||x<=0||*(int*)(t+0x54)<=0)return;
 if(cell(tree,0,done)==x||cell(tree,1,done)==x)return;
 A gs=((A(*)(void))(b+0x1dcb3c))(),db=gs?*(A*)(cl(gs)+0x168):0;
 if(!db)return;
 A row=((A(*)(A,int))(b+0x199b54))(db,x);
 if(!row||*(int*)cl(row)!=x)return;
 int c=column_of(db,x,(unsigned)done);
 if(c<0)return;
 int y=cell(tree,(unsigned)c,(unsigned)done);
 if(!y)y=cell(tree,1u-(unsigned)c,(unsigned)done);
 if(y)*(int*)(t+0x50)=y;
}
