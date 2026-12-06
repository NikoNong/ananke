/* The roster scrolls vertically. Keep retired controls allocated for the
 * upstream scene's cached pointers, but leave them with no drawn or hit area.
 * The Encyclopedia tab and the pagers inside its dialogs remain unchanged. */
static A roster_direct2937(A parent,const char *id){
 if(!parent)return 0;
 A child=clean(*(A*)(clean(parent)+0x120));
 for(unsigned count=0;child&&count<512;count++){
  if(named165(child,id))return child;
  A next=clean(*(A*)(child+0x138));if(next==child)break;child=next;
 }
 return 0;
}
static int general_roster_chrome2937(A form,A b){
 if(!form||!named165(form,"form_generalbank"))return 0;
 A body=find165(b,form,"tmp_body");if(!body)return 0;
 static const char retired[][16]={"sk13_open_art","sk13_open","btn_prev","btn_next"};
 int changed=0;
 for(unsigned i=0;i<sizeof(retired)/sizeof(retired[0]);i++){
  A widget=roster_direct2937(body,retired[i]);if(!widget)continue;
  if(*(unsigned char*)(widget+0x154)){
   ((void(*)(A,int))(b+0x2e5740))(widget,0);changed=1;
  }
  changed|=tb_size2925(widget,0.f,0.f,b);
 }
 return changed;
}
