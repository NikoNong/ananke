/* The upstream chapter scan accepts any matching UnlockCampaign edge. Raven
 * IF chapters require BOTH the corresponding normal finale and the previous
 * IF finale. Existing chapter progress is returned by the upstream routine
 * before this hook, and an existing stage in this chapter remains compatible. */
#include "receipts92.h"
#include "stage_tree165.h"
static R92P pointer143(R92P p,int offset){return p?(*(R92P *)(p+offset)&0x00fffffffffffffful):0;}
int raven_chapter_prerequisites143(R92P profile,int chapter,R92P b){
 if(chapter<56||chapter>58)return 1;
 if(!profile)return 0;
 R92P kernel=pointer143(profile,0x10);
 if(!kernel)return 0;
 R92P object=((R92P (*)(R92P,const char *))(b+0x1dd674))(kernel,"Stage");
 if(!object)return 0;
 R92P history=stage_address165(object)-8,end=history+0x38,node=pointer143(history,0x30);
 int normal=chapter==56?27404:chapter==57?27414:27424;
 int previous=chapter==57?27934:chapter==58?27954:0;
 int first=chapter==56?27931:chapter==57?27951:27961;
 int normal_done=0,previous_done=!previous;
 for(int count=0;node&&node!=end&&count<4096;count++){
  R92P row=pointer143(node,0x28);
  if(row){
   int id=*(int *)row,stars=*(int *)(row+4);
   if(id>=first&&id<first+4)return 1;
   if(stars>=1&&stars<=3){
    if(id==normal)normal_done=1;
    if(id==previous)previous_done=1;
   }
  }
  node=stage_next165(node,end);
 }
 return normal_done&&previous_done;
}
