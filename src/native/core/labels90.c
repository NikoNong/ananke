#include "ui50.h"

/* Called with the exact definition selected by the original skill renderer.
 * Reads only; it never selects a neighbouring slot or submits an upgrade. */
void crownless_skill_label90(void *root,void *definition,qs_uptr base){
 if(!root)return;
 void *label=((void *(*)(void *,const char *))(base+0x2e51c4))(root,"lbl_crownless_skill_name");
 if(!label)return;
 const char *text="";
 if(definition){
  qs_u32 id=*(qs_u32 *)definition;
  if(id>0&&id<0x40000000u)text=((const char *(*)(const char *,qs_u32))(base+0x36afc8))("skill_%d",id);
 }
 if(!text)text="";
 ((void (*)(void *,const char *))(base+0x2eb5b4))(label,text);
}
