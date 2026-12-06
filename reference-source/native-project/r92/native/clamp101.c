/* r101: General initializer entry clamp (F-05). 0x206b4c(general, id, rank, titleLv)
 * is the single constructor used by HQ load, recruitment, scripts and battle births.
 * Rank and nobility Lv outside [1, current maximum] are clamped before the original
 * code looks the rows up, so a missing row can no longer be stored as a null pointer. */
#include "ui50.h"
extern int rank_limit59(void *cfg,qs_uptr b);
static void *config101(qs_uptr b){
 void *game=((void *(*)(void))(b+0x1dcb3c))();
 return game?*(void **)((qs_uptr)game+0x168):0;
}
static int clamp101(int v,int hi){if(v<1)return 1;if(hi>=1&&v>hi)return hi;return v;}
/* Returns (titleLv << 32) | rank. */
qs_uptr init_clamp101(int rank,int lv,qs_uptr b){
 void *cfg=config101(b);
 if(cfg){
  int rmax=rank_limit59(cfg,b);
  rank=clamp101(rank,rmax);
  if(!((void *(*)(void *,int))(b+0x19c7e4))(cfg,rank))rank=1;
  int nmax=((int (*)(void *))(b+0x19c9c0))(cfg);
  lv=clamp101(lv,nmax);
 }else{
  if(rank<1)rank=1;
  if(lv<1)lv=1;
 }
 return ((qs_uptr)(qs_u32)lv<<32)|(qs_u32)rank;
}
/* Interface reserved for the new nobility table (Lexi 2026-11-16): automatic catch-up
 * after load is NOT enabled in r101; nothing branches here. Returns the Lv unchanged. */
int nobility_catchup101(void *general,int lv,qs_uptr b){(void)general;(void)b;return lv;}
