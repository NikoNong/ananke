/* Small render-thread-only LRU keeps recently used UI textures in the stock
 * texture map. Original lookup, upload, ownership and context teardown remain
 * authoritative. No world textures, failed loads or unbounded allocations. */
#pragma clang section text=".text147" rodata=".rodata147"
typedef unsigned long A;
typedef unsigned U;
extern A ui_base50(void);
extern A texture_stock149(A,const char*);
#include "render_texture_lease124.h"
/* Original batching layout: SetTexture/EndBatch records six borrowed texture
 * pointers per 0x48-byte command; the current batch is not recorded yet.
 * A last-reference release must consume any borrowing batch first. This also
 * covers uncached 1024x2048 fog charts and bounded LRU eviction, without
 * widening the cache, leaking references, or suppressing a draw. */
__attribute__((used)) void render_texture_release124(A graphics,A texture){
 A b=ui_base50();
 if(texture&&*(U*)(texture+8)==1u){
  int borrowed=0;
  if(*(U*)(graphics+0x119d0ul))
   for(U slot=0;slot<6u;slot++)if(*(A*)(graphics+0x50ul+(A)slot*8ul)==texture)borrowed=1;
  U count=*(U*)(graphics+0x119c8ul);
  for(U i=0;!borrowed&&i<count&&i<1000u;i++)
   for(U slot=0;slot<6u;slot++)
    if(*(A*)(graphics+0x90ul+(A)i*0x48ul+(A)slot*8ul)==texture)borrowed=1;
  if(borrowed){
   A vtable=*(A*)graphics;
   ((void(*)(A))(*(A*)(vtable+0x88ul)))(graphics);
  }
 }
 ((void(*)(A,A))(b+0x17404c))(graphics,texture);
}
#define S149 0xbc9e000ul /* exclusive: this 8 KiB window is the UI texture LRU, not Mod5 state */
#define LIMIT149 (24u*1024u*1024u)
#define N149 96
typedef struct {A texture,used;U bytes,reserved;} Entry149;
typedef struct {U magic,bytes;A graphics,serial;U hits,retained,evicted,clears;Entry149 entries[N149];} Cache149;
_Static_assert(sizeof(Cache149)<=0x2000,"texture149 state reservation");
static Cache149 *state(A b){Cache149*s=(void*)(b+S149);if(s->magic!=0x149ca714u){unsigned char*p=(void*)s;for(U i=0;i<sizeof(*s);i++)p[i]=0;s->magic=0x149ca714u;}return s;}
static int prefix(const char*s,const char*p){while(*p){if(*s++!=*p++)return 0;}return 1;}
static void drop(Cache149*s,U i,A b){Entry149*e=s->entries+i;A t=e->texture;if(!t)return;s->bytes-=e->bytes;*e=(Entry149){0};s->evicted++;
 render_texture_release124(s->graphics,t);}
void texture_clear149(A graphics){A b=ui_base50();Cache149*s=state(b);if(s->graphics!=graphics)return;
 for(U i=0;i<N149;i++)drop(s,i,b);s->graphics=0;s->serial=0;s->clears++;}
static U oldest(Cache149*s){U k=0;for(U i=0;i<N149;i++){if(!s->entries[i].texture)return i;if(s->entries[i].used<s->entries[k].used)k=i;}return k;}
static U victim(Cache149*s){U k=N149;for(U i=0;i<N149;i++)if(s->entries[i].texture&&(k==N149||s->entries[i].used<s->entries[k].used))k=i;return k;}
/* R177C (界面 C/D): 原版图集表加载 0x3dc4a4/0x3dcc24、0x3d9c80->0x3da194 和
 * 位图字体 0x3e0440 拿到贴图后会把 t+0x10 起的尺寸字段按 HD 比例原地缩放。
 * 原版里图集卸载后引用归零、贴图销毁，下次重新解码，所以只缩一次；被本缓存
 * 多持有一个引用后同一对象回到图集，尺寸再缩一半，UV=像素矩形/尺寸 每次重进
 * 宽高各翻倍（战术卡 1->4->16->64 张，然后空白；商店 image_purchase_hd 同源）。
 * 这些调用方和全部 image/image_* 图集贴图一律不保留，并释放已有的额外引用。 */
static int scaling_caller149(A ra,A b){A va=ra-b;
 return va==0x3dc4a8ul||va==0x3dcc28ul||va==0x3da198ul||va==0x3e0444ul;}
static void release_extra149(A t,A b){Cache149*s=state(b);
 for(U i=0;i<N149;i++)if(s->entries[i].texture==t)drop(s,i,b);}
#include "atlas_limit2930.inc"
A texture_load_from149(A graphics,const char*name,A ra);
A texture_load149(A graphics,const char*name){
 return texture_load_from149(graphics,name,(A)__builtin_return_address(0));}
A texture_load_from149(A graphics,const char*name,A ra){
 A t=portrait_texture2930(graphics,name);if(!t||!name)return t;
 {A b=ui_base50();Cache149*s=state(b);
  if(scaling_caller149(ra,b)||prefix(name,"image/image_")){
   if(s->graphics==graphics)release_extra149(t,b);
   return t;}}
 /* R167: every retained UI prefix starts with image/. Root map/model names
  * and image/units/ can never be retained. Skip their 96-slot UI scan after
  * the stock load, without caching a world texture or changing references.
  * All other names keep the original cache and full whitelist path below. */
 if(name[0]!='i'||prefix(name,"image/units/"))return t;
 A b=ui_base50();Cache149*s=state(b);
 if(s->graphics&&s->graphics!=graphics)return t;
 s->graphics=graphics;
 for(U i=0;i<N149;i++)if(s->entries[i].texture==t){s->entries[i].used=++s->serial;s->hits++;return t;}
 int portrait=prefix(name,"image/generalphoto/"),hall=prefix(name,"image/crownless/recruitment-hall149.png");
 if(!portrait&&!prefix(name,"image/tex_")&&
    !prefix(name,"image/conquest_")&&!prefix(name,"image/crownless/menu_")&&
    !prefix(name,"image/crownless/kb2912/")&&!hall)return t;
 U w=*(U*)(t+0x18),h=*(U*)(t+0x1c);
 if(!w||!h||w>4096||h>4096)return t;
 A pixels=(A)w*h;U bytes=(U)(pixels*4);
 if(pixels>(hall?2048u*1024u:1024u*1024u)||(portrait&&bytes>1024u*1024u))return t;
 /* Allow for a full mip chain even when this asset uses none. */
 bytes+=bytes/3;
 while(s->bytes+bytes>LIMIT149){U k=victim(s);if(k==N149)return t;drop(s,k,b);}
 U i=oldest(s);drop(s,i,b);
 ((void(*)(A))(b+0x176994))(t);
 s->entries[i]=(Entry149){t,++s->serial,bytes,0};s->bytes+=bytes;s->retained++;
 return t;
}
