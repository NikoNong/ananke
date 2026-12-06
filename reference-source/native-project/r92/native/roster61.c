#include "native_layout72.h"
/* Extended conquest roster. Stock country fields/records keep their layout.
 * Extras live outside the stock 16-word array, and travel INSIDE the ordinary
 * save payload (before its existing outer digest), including all backups.
 * The original author's map footer and loader are called intact. */
typedef unsigned int U;
typedef unsigned long P;
#define LIMIT61 1024u
#define COUNTRIES61 1024u
typedef struct {P owner;U restored,reserved;} Node61;
typedef struct {const unsigned char *pending;U bytes,records;Node61 nodes[COUNTRIES61];U extras[COUNTRIES61][LIMIT61-16];} State61;
_Static_assert(sizeof(State61)<=0x410000,"roster state segment");
static State61 *state(P b){return (void *)(b+JL_ROSTER72);}
static U *extra(Node61 *n,P b){State61 *s=state(b);return s->extras[n-s->nodes];}
static U word(P p,P n){return *(U *)(p+n);}
static P ptr(P p,P n){return *(P *)(p+n);}
static U hash(const unsigned char *p,U n){U h=2166136261u;for(U i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
static U number(P p){U s=word(p,16),v=word(p,(s&3)*4)^(s+0x24d4e5),h=0;for(U i=0;i<4;i++)h=h*131+((v>>(8*i))&255);return (h^(U)p)==word(p,20)?v:0xffffffffu;}
static void set(P p,U v){U h=0;for(U i=0;i<4;i++)h=h*131+((v>>(8*i))&255);for(U i=0;i<4;i++)*(U *)(p+i*4)=0;*(U *)(p+4)=v^(1+0x24d4e5);*(U *)(p+16)=1;*(U *)(p+20)=h^(U)p;}
/* Runtime identities cross tagged C++ callbacks and clean Lua/native views.
 * Normalize only our lookup key; owning engine pointers are never rewritten. */
static Node61 *node(P c,P b,int create){c&=0x00fffffffffffffful;if(!c)return 0;State61 *s=state(b);Node61 *empty=0;for(U i=0;i<COUNTRIES61;i++){Node61 *n=&s->nodes[i];if(n->owner==c)return n;if(!n->owner&&!empty)empty=n;}if(!create||!empty)return 0;empty->owner=c;empty->restored=0;for(U i=0;i<LIMIT61-16;i++)extra(empty,b)[i]=0;return empty;}
void roster_clear61(P b){State61 *s=state(b);for(U i=0;i<COUNTRIES61;i++)s->nodes[i].owner=0;}
void roster_ctor61(P c,P b){Node61 *n=node(c,b,0);if(n)n->owner=0;}
U roster_get61(P c,U i,P b){if(i>=LIMIT61)return 0;if(i<16)return word(c,0x334+i*4);Node61 *n=node(c,b,0);return n?extra(n,b)[i-16]:0;}
static int put(P c,U i,U id,P b){if(i>=LIMIT61)return 0;if(i<16){*(U *)(c+0x334+i*4)=id;return 1;}Node61 *n=node(c,b,1);if(!n)return 0;extra(n,b)[i-16]=id;return 1;}
P roster_append61(P c,U id,P b){U used=number(c+0x374),cap=number(c+0x38c);if(id&&used<cap&&used<LIMIT61&&put(c,used,id,b))set(c+0x374,used+1);return c;}
int roster_index61(P c,U id,P b){U used=number(c+0x374);if(!id||used>LIMIT61)return -1;for(U i=0;i<used;i++)if(roster_get61(c,i,b)==id)return (int)i;return -1;}
int roster_contains61(P c,U id,P b){return roster_index61(c,id,b)>=0;}
int roster_full61(P c,P b){U used=number(c+0x374),cap=number(c+0x38c);if(used>LIMIT61||cap>LIMIT61)return 1;if(used<cap)return 0;for(U i=0;i<cap;i++)if(!roster_get61(c,i,b))return 0;return 1;}
void roster_rebuild61(P c,P b){P owner=ptr(c,0x3c0),hq=0;if(owner&&!*(unsigned char *)(owner+0x264))hq=owner+0x58;else {if(!owner&&*(unsigned char *)(c+0x138))return;P game=((P (*)(void))(b+0x1dcb3c))();hq=((P (*)(P))(b+0x1e03c8))(game);}if(!hq)return;P manager=ptr(hq,0x28);U used=number(c+0x374);if(!manager||used>LIMIT61)return;U kept=0,ids[LIMIT61];for(U i=0;i<used;i++){U id=roster_get61(c,i,b);if(id&&((P (*)(P,U))(b+0x1c8d58))(manager,id))ids[kept++]=id;}for(U i=0;i<16;i++)*(U *)(c+0x334+4*i)=0;Node61 *n=node(c,b,0);if(n)for(U i=0;i<LIMIT61-16;i++)extra(n,b)[i]=0;for(U i=0;i<kept;i++)put(c,i,ids[i],b);set(c+0x374,kept);}

/* Payload entries: country runtime Id, exact final cap, used, ordered u32 IDs.
 * Footer: 8-byte magic, version, original length, payload length, entries,
 * FNV checksum, reserved=0. No pointer or machine-specific value is serialized. */
static const unsigned char magic61[8]={'J','L','R','6','1','S','A','V'};
static const unsigned char *find(P c,P b){State61 *s=state(b);const unsigned char *p=s->pending;for(U i=0;p&&i<s->records;i++){U used=word((P)p,8);if(word((P)p,0)==word(c,0))return p;p+=12+used*4;}return 0;}
U roster_load61(P c,const unsigned char *record,P b){Node61 *n=node(c,b,0);if(n)n->owner=0;for(U i=0;i<16;i++)*(U *)(c+0x334+i*4)=0;const unsigned char *e=find(c,b);U used=0;if(e){used=word((P)e,8);n=node(c,b,1);if(!n)return 0;n->restored=1;for(U i=0;i<used;i++)put(c,i,word((P)e,12+4*i),b);set(c+0x38c,word((P)e,4));}else {for(U i=0;i<16;i++){int id=*(const short *)(record+0x114+i*2);if(id>0)put(c,used++,id,b);}}return used;}
void roster_modern61(P c,const unsigned char *records,U count,P b){Node61 *n=node(c,b,0);if(n&&n->restored)return;if(count>16)count=16;U cap=number(c+0x38c);for(U i=0;i<16;i++)*(U *)(c+0x334+i*4)=i<count?word((P)records,i*0x230):0;set(c+0x374,count);set(c+0x38c,cap>16&&cap<=LIMIT61?cap:count);}
static P failed_save(P raw,U *size,P b){*size=0;((void (*)(P))(b+0x1580f0))(raw);return 0;}
P roster_save_world61(P world,U *size,U mode,P b){P raw=((P (*)(P,U *,U))(b+0x1ac1000))(world,size,mode);if(!raw||!size||!*size||(mode&1))return raw;P manager=ptr(world,0x290);if(!manager)return raw;U countries=((U (*)(P))(b+0x1b7060))(manager),bytes=0,records=0;if(countries>COUNTRIES61)return failed_save(raw,size,b);for(U i=0;i<countries;i++){P c=((P (*)(P,U))(b+0x1b7030))(manager,i);U used=number(c+0x374),cap=number(c+0x38c);if(used>cap||cap>LIMIT61)return failed_save(raw,size,b);for(U j=0;j<used;j++)if(!roster_get61(c,j,b))return failed_save(raw,size,b);if(used||cap){bytes+=12+used*4;records++;}}if(!records)return raw;U old=*size;if(old>32*1024*1024||bytes>8*1024*1024)return failed_save(raw,size,b);P out=((P (*)(P))(b+0x1770c00))((P)old+bytes+32);if(!out){*size=0;((void (*)(P))(b+0x1580f0))(raw);return 0;}for(U i=0;i<old;i++)*(unsigned char *)(out+i)=*(unsigned char *)(raw+i);P p=out+old;for(U i=0;i<countries;i++){P c=((P (*)(P,U))(b+0x1b7030))(manager,i);U used=number(c+0x374),cap=number(c+0x38c);if(used>LIMIT61||cap>LIMIT61||(!used&&!cap))continue;*(U *)p=word(c,0);*(U *)(p+4)=cap;*(U *)(p+8)=used;for(U j=0;j<used;j++)*(U *)(p+12+j*4)=roster_get61(c,j,b);p+=12+used*4;}for(U i=0;i<8;i++)*(unsigned char *)(p+i)=magic61[i];*(U *)(p+8)=1;*(U *)(p+12)=old;*(U *)(p+16)=bytes;*(U *)(p+20)=records;*(U *)(p+24)=hash((void *)(out+old),bytes);*(U *)(p+28)=0;*size=old+bytes+32;((void (*)(P))(b+0x1580f0))(raw);return out;}
int roster_load_world_reason61(P world,const unsigned char *raw,U size,U mode,U flags,P b,U *why){*why=0;State61 *s=state(b);s->pending=0;s->records=s->bytes=0;U old=size;if(raw&&size>=32){const unsigned char *f=raw+size-32;int tagged=1;for(U i=0;i<8;i++)if(f[i]!=magic61[i])tagged=0;if(tagged){old=word((P)f,12);U bytes=word((P)f,16),records=word((P)f,20);if(word((P)f,8)!=1||word((P)f,28)||old<0x88||old>size-32||bytes!=size-32-old||bytes>8*1024*1024||records>COUNTRIES61||hash(raw+old,bytes)!=word((P)f,24)){*why=14;return 0;}U off=0;for(U i=0;i<records;i++){if(bytes-off<12){*why=14;return 0;}const unsigned char *e=raw+old+off;U cap=word((P)e,4),used=word((P)e,8);if(cap>LIMIT61||used>cap||used>(bytes-off-12)/4){*why=14;return 0;}for(U j=0;j<used;j++)if(!word((P)e,12+j*4)){*why=14;return 0;}/* Duplicate country records are ambiguous. */U prior=0;for(U j=0;j<i;j++){if(word((P)(raw+old+prior),0)==word((P)e,0)){*why=14;return 0;}prior+=12+4*word((P)(raw+old+prior),8);}off+=12+used*4;}if(off!=bytes){*why=14;return 0;}s->pending=raw+old;s->records=records;s->bytes=bytes;}}
 int result=((int (*)(P,const unsigned char *,U,U,U))(b+0x1ac1350))(world,raw,old,mode,flags);
 if(!result)*why=15; /* R177: the original/author world reader refused. *//* Original/TN code can rewrite the first 16 and cap after country loading.
  * Reapply a validated extension only after successful whole-world loading. */
 if(result&&s->pending){P manager=ptr(world,0x290);if(manager){U count=((U (*)(P))(b+0x1b7060))(manager);if(count>COUNTRIES61){result=0;*why=16;}else for(U i=0;i<count;i++){P c=((P (*)(P,U))(b+0x1b7030))(manager,i);if(c&&find(c,b)){U used=roster_load61(c,0,b);set(c+0x374,used);}}}}
 s->pending=0;s->records=s->bytes=0;return result;}
int roster_load_world61(P world,const unsigned char *raw,U size,U mode,U flags,P b){U why;return roster_load_world_reason61(world,raw,size,mode,flags,b,&why);}
extern U quota10(U original,P b);
U roster_quota61(U computed,P b){
#ifdef TTZL_PUBLIC55
 return 24;
#else
 U chosen=quota10(0,b);U result=chosen?chosen:computed;return result>LIMIT61?LIMIT61:result;
#endif
}
