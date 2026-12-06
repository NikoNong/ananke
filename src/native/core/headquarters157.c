/* HQ range at 0x77405c8 used 295-pixel rows although its current XML uses
 * 250-pixel rows. Keep the existing HQ binder, cached update and skin path;
 * calculate the viewport range from the real repeater dimensions. */
#include "ui50.h"
#include "speed_protocol17.h"
typedef unsigned long H;
extern H ui_base50(void);
static H hp(H p,H off){return *(H*)(p+off);}
static int metric(float f){return f>0.f&&f<=100000.f;}
__attribute__((used)) int hq_range157(H scene,int *first,int *last){
 if(!scene||!first||!last)return 0;
 H rep=hp(scene,0x280),viewer=hp(scene,0x290);if(!rep||!viewer)return 0;
 H begin=hp(rep,0x1d0),end=hp(rep,0x1d8);
 if(!begin||end<begin||(end-begin)%8||end-begin>0x80000)return 0;
 unsigned count=(end-begin)/8;if(!count)return 0;
 float width=*(float*)(rep+0x3c),cw=*(float*)(rep+0x1b8),ch=*(float*)(rep+0x1bc);
 float height=*(float*)(viewer+0x40),offset=*(float*)(viewer+0x23c);
 if(!metric(width)||!metric(cw)||!metric(ch)||!metric(height)||!(offset>=-100000000.f&&offset<=1000000.f))return 0;
 unsigned columns=(unsigned)(width/cw+.0001f);if(!columns||columns>64)return 0;
 unsigned rows=(count+columns-1)/columns;
 float top=offset<0.f?-offset:0.f;
 if(top>rows*ch)top=(rows-1)*ch;
 unsigned start=(unsigned)(top/ch),endrow=(unsigned)((top+height)/ch)+2;
 if(start)start--;if(endrow>rows)endrow=rows;
 *first=(int)(start*columns);*last=(int)(endrow*columns<count?endrow*columns:count);
 return 1;
}
