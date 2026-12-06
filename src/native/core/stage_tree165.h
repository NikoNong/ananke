/* Read-only std::map successor for the pinned Stage manager. Android heap
 * tags must not participate in node/sentinel identity comparisons. Do not
 * pass a stripped sentinel into the stock iterator: it compares tagged
 * parent links before returning, so masking its result would be too late.
 * This helper owns no pointers and never rewrites the original container. */
#ifndef CROWNLESS_STAGE_TREE165_H
#define CROWNLESS_STAGE_TREE165_H
static inline R92P stage_address165(R92P p){return p&0x00fffffffffffffful;}
static inline R92P stage_link165(R92P p,unsigned offset){
 p=stage_address165(p);return p?stage_address165(*(R92P *)(p+offset)):0;
}
static inline R92P stage_next165(R92P node,R92P end){
 node=stage_address165(node);end=stage_address165(end);
 if(!node||node==end)return end;
 R92P right=stage_link165(node,8);
 if(right){
  for(unsigned n=0;n<4096;n++){
   if(right==end)return 0;
   R92P left=stage_link165(right,0);if(!left)return right;
   right=left;
  }
  return 0;
 }
 for(unsigned n=0;n<4096;n++){
  R92P parent=stage_link165(node,0x10);
  if(!parent||parent==end)return parent;
  if(stage_link165(parent,8)!=node)return parent;
  node=parent;
 }
 return 0;
}
#endif
