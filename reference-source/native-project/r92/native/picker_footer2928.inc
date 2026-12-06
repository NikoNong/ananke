/* A non-interactive shared nameplate under the cross-fading portraits. Size
 * it from the game's current font and safe-area-scaled portrait column. */
static int picker_footer_fit2928(A form,A b){
 A label=child(form,"kb2912_cty_leader_name",b),plate=child(form,"kb2912_cty_midbar",b);
 A middle=child(form,"kb2912_cty_mid",b);
 if(!label||!plate||!middle)return 0;
 float column=*(float*)(middle+0x3c),sc=column/328.f;
 if(!(sc>0.f))return 0;
 float room=column-42.f*sc,ink=0.f;
 /* Changing the CLabel font invalidates its text run; the current displayed
  * UTF-8 string must be submitted again before measuring the new face. */
 A value=label+0x180;
 const char *current=*(unsigned char*)value&1?(const char*)ptr(value,16):(const char*)(value+1);
 char name[256];append(name,0,sizeof(name),current);
 static const char fonts[][16]={"font_kb_cty_18","font_kb_cty_15","font_kb_cty_13","font_kb_cty_11"};
 for(U i=0;i<sizeof(fonts)/sizeof(*fonts);i++){
  era_font(label,fonts[i],b);text_raw(label,name,b);
  ink=((float(*)(A))(b+0x2ebb40))(label);
  if(ink<=room)break;
 }
 if(!(ink>=0.f&&ink<8192.f))return 0;
 float width=cty_clamp(ink+28.f*sc,98.f*sc,column-14.f*sc);
 float inset=10.f*sc,left=(column-width)*.5f,top=320.f*sc,h=30.f*sc;
 int changed=0;A boxes[2]={plate,label};
 for(U i=0;i<2;i++){
  A box=boxes[i];float x=left+(i?inset:0.f),w=width-(i?2.f*inset:0.f);
  if(cty_abs(*(float*)(box+0x3c)-w)>.05f||cty_abs(*(float*)(box+0x40)-h)>.05f){
   set_size(box,w,h,b);changed=1;
  }
  if(cty_abs(*(float*)(box+0x5c)-x)>.05f||cty_abs(*(float*)(box+0x60)-top)>.05f){
   set_margin4(box,x,top,0.f,0.f,b);changed=1;
  }
 }
 return changed;
}
