/* Android calls this on the GL thread after the real EGL surface changes.
 * The upstream entry is a RET. Keep the running engine/resources/world and
 * update its existing orthographic canvas and touch conversion together. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
typedef unsigned long A;
static A clean(A p){return p&0x00fffffffffffffful;}
__attribute__((used)) void viewport_resize165(A env,A type,int width,int height){
 (void)env;(void)type;
 if(width<320||height<240||width>32768||height>32768)return;
 A b=ui_base50(),k=clean(((A(*)(void))(b+0x1dcb3c))());
 A g=clean(((A(*)(void))(b+0x16d8ec))());
 if(!k||!g)return;
 int oldw=*(int*)(k+0x60),oldh=*(int*)(k+0x64),lh=*(int*)(k+0x5c);
 float density=*(float*)(k+0x9c);
 /* Android is sensor-landscape; preserve other platforms' rotated paths. */
 if(oldw<=0||oldh<=0||lh<240||lh>4096||*(unsigned*)(g+0x20)!=0||
    !(density>=.25f&&density<=2.f))return;
 if(oldw==width&&oldh==height&&*(int*)(g+0x10)==width&&*(int*)(g+0x14)==height)return;
 int lw=(int)((A)lh*(unsigned)width/(unsigned)height);
 if(lw<160||lw>16384)return;
 *(int*)(k+0x60)=width;*(int*)(k+0x64)=height;
 *(int*)(k+0x58)=lw;
 *(int*)(k+0x68)=(int)(lw/density);*(int*)(k+0x6c)=(int)(lh/density);
 *(int*)(g+0x10)=width;*(int*)(g+0x14)=height;
 *(int*)(g+0x18)=lw;*(int*)(g+0x1c)=lh;
 *(float*)(g+8)=(float)width/lw;*(float*)(g+12)=(float)height/lh;
 ((void(*)(A,unsigned))(b+0x1708bc))(g+0x48530,1);
 ((void(*)(int,int,int,int))(b+0x156a60))(0,0,width,height); /* glViewport */
 ((void(*)(int,int,int,int))(b+0x15bd00))(0,0,width,height); /* glScissor */
 A gui=clean(((A(*)(void))(b+0x2e8ef4))());
 if(gui){
  *(float*)(gui+0x14c)=(float)lw;*(float*)(gui+0x150)=(float)lh;
  ((void(*)(A))(b+0x2e4f08))(gui);
 }
 /* A drag belongs to the old coordinate system; do not complete it on a
  * different button after a resize. Normal subsequent touches use g+8/+12. */
 A touch=((A(*)(void))(b+0x176780))();
 if(touch)((void(*)(A))(b+0x17678c))(touch);
 {extern void kb2912_on_viewport(unsigned long,float,float);
  kb2912_on_viewport((unsigned long)b,(float)lw,(float)lh);}
}
