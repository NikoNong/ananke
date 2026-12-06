/* Use the two distinct Building accessors that the city and district
 * purchasing screens call. Their caps include scenario/technology bonuses. */
static A capacity_ptr2926(A p,unsigned off){return p?clean(*(A*)(clean(p)+off)):0;}
static int capacity_int2926(A p,unsigned off){return p?*(int*)(clean(p)+off):0;}
static char* capacity_copy2926(char*d,const char*s){while((*d=*s++))d++;return d;}
static char* capacity_num2926(char*d,unsigned n){
 char rev[10];unsigned c=0;do{rev[c++]='0'+n%10;n/=10;}while(n&&c<sizeof(rev));while(c)*d++=rev[--c];*d=0;return d;
}
static void capacity_vis2926(A b,A widget,int on){
 if(widget && !!*(unsigned char*)(clean(widget)+0x154)!=on)
  ((void(*)(A,int))(b+0x2e5740))(widget,on);
}
static void capacity_line2926(A b,A widget,int inside,int used,int cap,int next,int en){
 if(!widget)return;
 if(used<0||used>999||cap<0||cap>999){capacity_vis2926(b,widget,0);return;}
 unsigned nextVal=next>0&&next<=999?(unsigned)next:0;
 /* Cache only a presentation signature on this label. Its lifetime is native
  * form-owned; values, next tier and language can all change after a load. */
 A signature=1ul+((A)used|((A)cap<<10)|((A)nextVal<<20)|((A)en<<30));
 if(*(A*)(clean(widget)+0x1a0)!=signature){
  char line[128];char *d=capacity_copy2926(line,en?(inside?"City  ":"District  "):(inside?"城内  ":"辖区  "));
  d=capacity_num2926(d,(unsigned)used);d=capacity_copy2926(d," / ");d=capacity_num2926(d,(unsigned)cap);
  if(used>=cap)d=capacity_copy2926(d,en?"  Full":"  已满");
  if(nextVal){d=capacity_copy2926(d,en?"\nNext base  ":"\n下级基础上限  ");capacity_num2926(d,nextVal);}
  ((void(*)(A,const char*))(b+0x2eb5b4))(widget,line);
  *(A*)(clean(widget)+0x1a0)=signature;
 }
 capacity_vis2926(b,widget,1);
}
static void facility_capacity2926(A f,A b,const char*sceneName,int areaOffset){
 A inside=find165(b,f,"grok_capacity_city"),outside=find165(b,f,"grok_capacity_district");
 if(!inside||!outside)return;
 A k=clean(((A(*)(void))(b+0x1dcb3c))());
 A scene=k?((A(*)(A,const char*))(b+0x1df63c))(k,sceneName):0;
 if(!scene||capacity_ptr2926(scene,8)!=k||capacity_ptr2926(scene,0x60)!=clean(f))goto empty;
 A area=capacity_ptr2926(scene,(unsigned)areaOffset),city=capacity_ptr2926(area,0xe8);
 if(!area||!capacity_ptr2926(area,0x1d0))goto empty;
 A cfg=capacity_ptr2926(city,0x80);
 if(capacity_int2926(cfg,4)!=7){
  A center=capacity_ptr2926(area,0x18);
  if(!center||capacity_ptr2926(center,0x1d0)!=capacity_ptr2926(area,0x1d0))goto empty;
  city=capacity_ptr2926(center,0xe8);cfg=capacity_ptr2926(city,0x80);
 }
 if(!cfg||capacity_int2926(cfg,4)!=7)goto empty;
 int level=capacity_int2926(cfg,8);
 if(level<1||level>128)goto empty;
 A db=capacity_ptr2926(k,0x168);
 A next=db?((A(*)(A,int,int))(b+0x19a278))(db,7,level+1):0;
 if(next&&(capacity_int2926(next,4)!=7||capacity_int2926(next,8)!=level+1))next=0;
 int inUse=((int(*)(A))(b+0x1fb654))(city),inCap=((int(*)(A))(b+0x1fb59c))(city);
 int outUse=((int(*)(A))(b+0x1fb4c0))(city),outCap=((int(*)(A))(b+0x1fb5f8))(city);
 int compact=named165(f,"form_city")||named165(f,"form_build_structure");
 if(inUse<0||inUse>999||outUse<0||outUse>999||inCap<0||inCap>999||outCap<0||outCap>999)goto empty;
 int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 capacity_line2926(b,inside,1,inUse,inCap,compact?0:capacity_int2926(next,0x60),en);
 capacity_line2926(b,outside,0,outUse,outCap,compact?0:capacity_int2926(next,0x64),en);
 if(compact)capacity_vis2926(b,find165(b,f,"group_num"),0);
 return;
empty:
 /* The same window can be reused or the selection may have moved on. */
 if(*(unsigned char*)(clean(inside)+0x154)||*(unsigned char*)(clean(outside)+0x154)){
  capacity_vis2926(b,inside,0);capacity_vis2926(b,outside,0);
  if(named165(f,"form_city")||named165(f,"form_build_structure"))
   capacity_vis2926(b,find165(b,f,"group_num"),1);
 }
}
