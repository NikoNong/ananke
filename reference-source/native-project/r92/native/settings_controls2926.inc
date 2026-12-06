#pragma clang section text=".text147" rodata=".rodata147"
/* SceneOption::Open snapshots ToggleFlag bit 0 (grid) at +2a4. The stock click callback
 * updates the kernel preference, not that snapshot (which Close compares).
 * Read current state for rendering; never overwrite the entry snapshot. */
static void switch_face2926(P form,const char *id,int on,P b){
 P face=child(form,id,b);if(!face)return;
 P parent=*(P*)(face+0x118);if(!parent)return;
 /* Keep the original Button/click handler and the hidden stock knob. State
  * comes from the live kernel preference; no saved snapshot is overwritten. */
 P caption=child(parent,"settings_switch_caption124",b);if(!caption)return;
 visible(face,0,b);
 unsigned state=*(unsigned char*)(parent+0x155)?(on?2u:1u):3u;
 unsigned en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 unsigned stamp=0x12400000u|(en<<8)|state;
 if(*(P*)(caption+0x1a0)==stamp)return;
 const char *word=state==2?(en?"On":"开"):state==1?(en?"Off":"关"):(en?"Unavailable":"不可用");
 ((void(*)(P,const char*))(b+0x2eb5b8))(caption,word);
 ((void(*)(P,unsigned))(b+0x2eba34))(caption,0xffcae8f5u);
 *(float*)(caption+0x158)=1.f;visible(caption,1,b);
 *(P*)(caption+0x1a0)=stamp;
}
__attribute__((used,noinline)) void option_switches2926(P scene,P b){
 if(!scene||*(P*)scene!=b+0x8c65a8)return;
 P form=*(P*)(scene+0x60);if(!form)return;
 P kernel=*(P*)(scene+8);
 int grid=((int(*)(P,const char*,int))(b+0x1ddfa8))(kernel,"ToggleFlag",0);
 switch_face2926(form,"grok_switch_grid",grid&1,b);
 switch_face2926(form,"grok_switch_ad",*(unsigned char*)(scene+0x2a5),b);
}
#pragma clang section text=".text147" rodata=".rodata147"
