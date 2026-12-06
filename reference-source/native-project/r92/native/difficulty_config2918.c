/* Independent preference. Write a temporary file, flush, fsync and close it;
 * only a successful engine-relative rename replaces the committed choice.
 * Both paths resolve through the same original private-save-directory API. */
#include "difficulty2918_internal.h"
typedef R92P P;typedef R92U U;
#ifdef DIFFICULTY2918_HOST
extern void *difficulty2918_host_call(U offset);
#define FN(b,o,t) ((t)difficulty2918_host_call(o))
#else
#define FN(b,o,t) ((t)((b)+(o)))
#endif
static U crc(const U *v){
 const unsigned char*p=(const unsigned char*)v;U c=0xffffffffu;
 for(U i=0;i<16;i++){c^=p[i];for(U j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}
 return ~c;
}
static int read_file(P b,U *mode){
 U d[6]={0};P f=FN(b,0x1757438,P(*)(const char*,const char*))("cw-difficulty2918.dat","rb");
 if(!f)return 0;
 P n=FN(b,0x15f3d0,P(*)(void*,P,P,P))(d,1,sizeof(d),f);
 int closed=FN(b,0x163740,int(*)(P))(f);
 if(closed||n!=20||d[0]!=DIFFICULTY2918_MAGIC||d[1]!=DIFFICULTY2918_SCHEMA||
    d[2]>3||d[3]||d[4]!=crc(d))return 0;
 *mode=d[2];return 1;
}
static DifficultyState2918 *preference(P b){
 DifficultyState2918*s=difficulty2918_state(b);if(s->settingLoaded)return s;
 U mode=0;int valid=read_file(b,&mode);
 s->settingMode=mode;s->settingSequence=(U)valid;s->settingLoaded=1;return s;
}
__attribute__((used)) U difficulty2918_setting(P base){return preference(base)->settingMode;}
__attribute__((used)) int difficulty2918_set_setting(P base,U mode){
 if(mode>3)return 0;
 DifficultyState2918*s=preference(base);
 if(s->settingSequence&&s->settingMode==mode)return 1;
 U d[5]={DIFFICULTY2918_MAGIC,DIFFICULTY2918_SCHEMA,mode,0,0};d[4]=crc(d);
 P f=FN(base,0x1757438,P(*)(const char*,const char*))("cw-difficulty2918.tmp","wb");
 if(!f)return 0;
 P n=FN(base,0x160820,P(*)(const void*,P,P,P))(d,1,sizeof(d),f);
 int flushed=FN(base,0x161930,int(*)(P))(f),fd=FN(base,0x161220,int(*)(P))(f);
 long synced=fd<0?-1:FN(base,0x175a46c,long(*)(long))((long)fd);
 int closed=FN(base,0x163740,int(*)(P))(f);
 if(n!=sizeof(d)||flushed||synced||closed)return 0;
 if(!FN(base,0x17582fc,int(*)(const char*,const char*))("cw-difficulty2918.tmp","cw-difficulty2918.dat"))return 0;
 s->settingMode=mode;s->settingSequence=1;return 1;
}
