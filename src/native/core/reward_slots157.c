/* Scenario-achievement empty cells used to retain btn_item with null user
 * data; the stock tooltip dereferences it at 0x2ac314 (equipment) / 2ac2b4.
 * Keep valid item callbacks intact and remove empty cells from hit testing. */
typedef unsigned long R157;
extern R157 ui_base50(void);
extern void reward_item_stock157(R157,R157,R157);
static R157 read157(R157 p,unsigned off){return *(R157*)(p+off);}
static R157 child157(R157 p,const char *key,R157 b){return p?((R157(*)(R157,const char*))(b+0x2e51c4))(p,key):0;}
static R157 parent157(R157 p,const char *key,R157 b){return p?((R157(*)(R157,const char*))(b+0x2e528c))(p,key):0;}
static void show157(R157 p,int yes,R157 b){if(p)((void(*)(R157,int))(b+0x2e5740))(p,yes);}
static unsigned number157(R157 p){
 unsigned *w=(void*)p,seed=w[4],v=w[seed&3]^(seed+0x24d4e5u),h=0;
 for(unsigned i=0;i<4;i++)h=h*131+((v>>(8*i))&255);
 return (h^(unsigned)p)==w[5]?v:0;
}
__attribute__((used)) void reward_item157(R157 kernel,R157 button,R157 scene){
 if(!button||!scene)return;
 R157 cfg=read157(button,0x1a0);if(!cfg||!*(unsigned*)cfg)return;
 R157 b=ui_base50(),group=parent157(button,"group_item",b),tips=read157(scene,0x278);
 if(!group||!read157(group,0x118)||!tips||!child157(tips,"lbl_list_name",b)||!child157(tips,"lbl_list_desc",b))return;
 if(!parent157(button,"tpl_item1",b)&&!parent157(button,"tpl_item2",b))return;
 reward_item_stock157(kernel,button,scene);
}
void reward_prune157(R157 scene){
 if(!scene)return;
 R157 b=ui_base50(),form=read157(scene,0x60),rep=child157(form,"rpt_rewards",b);
 if(!rep)return;
 R157 begin=read157(rep,0x1d0),end=read157(rep,0x1d8),rows=read157(scene,0x290),last=read157(scene,0x298);
 if(!begin||end<begin||(end-begin)%8||end-begin>8192*8)return;
 if(!rows||last<rows||last-rows!=end-begin)return;
 for(R157 at=begin;at<end;at+=8){
  R157 row=read157(at,0);if(!row)continue;
  R157 reward=read157(rows+at-begin,0),definition=reward?read157(reward,0):0;
  for(unsigned i=0;i<2;i++){
   R157 cell=child157(row,i?"tpl_item2":"tpl_item1",b),button=child157(cell,"btn_item",b);
   R157 cfg=button?read157(button,0x1a0):0;
   unsigned expected=0;
   if(definition){
    if(i)expected=number157(definition+0x68);
    else {R157 item=read157(definition,0x50),enditem=read157(definition,0x58);if(item&&enditem>=item+0x30)expected=number157(item);}
   }
   int valid=expected&&cfg&&*(unsigned*)cfg==expected;
   if(!valid&&button)*(R157*)(button+0x1a0)=0;
   show157(cell,valid,b);
  }
 }
}
