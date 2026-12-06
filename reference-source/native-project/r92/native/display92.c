/* Resolve UI strings from the exact loaded source row, never from an ID map.
 * The lookup is read-only and does not initialize the game singleton. */
#include "display_data92.h"
#include "intrinsic_identity2927.h"
#include "raven_tables105.h"
typedef unsigned long DP92;
typedef unsigned int DU92;
typedef struct { DP92 text,cfg; DU92 binding,blocked; } DisplayCache92;
#define BINDING_CAP2927 2048u
typedef struct {DP92 cfg;DU92 row,key;} SourceBinding2927;
static DU92 hash2927(DP92 p){return (DU92)((p>>4)^(p>>14)^(p>>24))&(BINDING_CAP2927-1);}
typedef struct {
 DP92 manager,begin,end;
 DU92 initialized,count,overflow;
 SourceBinding2927 bindings[BINDING_CAP2927];
 DisplayCache92 entries[DISPLAY_CACHE92];
} DisplayState92;
_Static_assert(sizeof(DisplayState92)<=65536,"display cache exceeds reserved memory");
static DP92 pointer92(DP92 p,DP92 off){return *(DP92 *)(p+off);}
static const char *string92(DP92 p){return *(unsigned char *)p&1?(const char *)pointer92(p,16):(const char *)(p+1);}
static const char *pool92(DU92 off){return (const char *)display_strings92+off;}
static int equal92(const char *a,const char *b){
 if(!a||!b)return 0;
 for(DU92 i=0;i<1024;i++){if(a[i]!=b[i])return 0;if(!a[i])return 1;}
 return 0;
}
static int valid92(DP92 cfg,const DisplayRow92 *r){
 return cfg&&*(DU92 *)cfg==r->id&&equal92(string92(cfg+8),pool92(r->name))
  &&equal92(string92(cfg+32),pool92(r->ename))&&equal92(string92(cfg+56),pool92(r->photo));
}
static DU92 hash92(DP92 ptr){return (DU92)((ptr>>3)^(ptr>>13)^(ptr>>23))&(DISPLAY_CACHE92-1);}
static void insert92(DisplayState92 *s,DP92 text,DP92 cfg,DU92 row){
 if(!text)return;
 DU92 slot=hash92(text);
 for(DU92 i=0;i<DISPLAY_CACHE92;i++){
  DisplayCache92 *e=&s->entries[(slot+i)&(DISPLAY_CACHE92-1)];
  if(!e->text){e->text=text;e->cfg=cfg;e->binding=row;e->blocked=0;return;}
  if(e->text==text){
   if(e->cfg!=cfg||e->binding!=row)e->blocked=1;
   return;
  }
 }
}
#include "display_identity2927.inc"
