#include "picker_label2928.inc"
/* Measure after CLabel::Arrange. The country paper and map use the same safe
 * canvas; only the paper's scrolling child grows along with its contents. */
static __attribute__((noinline,section(".textpresentation2928"))) int cty_traits_fit(Kb2912 *s,A b,int reset_scroll){
 if(!s||!s->cty_form)return 0;
 A form=s->cty_form;int changed=0;
 for(U old=0;old<2;old++){
  A scroll=cty_node(form,"kb2912_cty_traits_scroll",old,b);
  if(!scroll)continue;
  if(reset_scroll){
   float d[2]={*(float*)(scroll+0x238),*(float*)(scroll+0x23c)};
   ((void(*)(A,const float*,int))(b+0x2ee1e0))(scroll,d,1);
   continue;
  }
  A body=cty_node(form,"kb2912_cty_traits_body",old,b);
  float width=*(float*)(scroll+0x3c),view=*(float*)(scroll+0x40),sc=width/364.f,top=0.f;
  if(!body||!(sc>0.f&&sc<8.f&&view>0.f))continue;
  for(U row=0;row<2;row++){
   A key=cty_node(form,row?"kb2912_cty_weak_key":"kb2912_cty_adv_key",old,b);
   A val=cty_node(form,row?"kb2912_cty_weak":"kb2912_cty_adv",old,b);
   float h=cty_clamp(((float(*)(A))(b+0x2ebbb8))(val)+2.f*sc,23.f*sc,800.f*sc);
   set_margin(key,0,top,b);set_size(key,82.f*sc,h,b);
   set_margin(val,85.f*sc,top,b);set_size(val,277.f*sc,h,b);top+=h+2.f*sc;
  }
  top+=5.f*sc;
  for(U family=0;family<2;family++){
   const char *prefix=family?"kb2912_cty_tech_":"kb2912_cty_unit_";
   char id[52];U suffix=append(id,0,sizeof(id),prefix);
   append(id,suffix,sizeof(id),"group");A group=cty_node(form,id,old,b);
   append(id,suffix,sizeof(id),"line");A line=cty_node(form,id,old,b);
   if(!group||!line)continue;
   set_margin(group,0,top,b);
   float inside=28.f*sc;
   for(U row=0;row<2;row++){
    A labels[2],icons[2];float high=26.f*sc;int shown=0;
    for(U col=0;col<2;col++){
     U k=row*2+col,p=append(id,suffix,sizeof(id),"name_");number(id,p,sizeof(id),k);labels[col]=cty_node(form,id,old,b);
     p=append(id,suffix,sizeof(id),"icon_");number(id,p,sizeof(id),k);icons[col]=cty_node(form,id,old,b);
     if(!labels[col]||!is_on(labels[col]))continue;
     picker_unit_caption2928(labels[col],b);
     shown=1;float h=((float(*)(A))(b+0x2ebbb8))(labels[col])+3.f*sc;
     if(h>high&&h<800.f*sc)high=h;
    }
    if(!shown)continue;
    for(U col=0;col<2;col++){
     float x=182.f*sc*col;set_margin(icons[col],x,inside+(high-26.f*sc)*.5f,b);
     set_margin(labels[col],x+32.f*sc,inside,b);set_size(labels[col],147.f*sc,high,b);
    }
    inside+=high+6.f*sc;
   }
   float h=((float(*)(A))(b+0x2ebbb8))(line)+5.f*sc;
   h=cty_clamp(h,18.f*sc,2600.f*sc);
   set_margin(line,0,inside+2.f*sc,b);set_size(line,360.f*sc,h,b);
   float group_height=inside+2.f*sc+h+6.f*sc;
   set_size(group,width,group_height,b);top+=group_height+8.f*sc;
  }
  float total=top+6.f*sc;if(total<view)total=view;
  if(cty_abs(*(float*)(body+0x40)-total)>.05f)changed=1;
  set_size(body,width,total,b);
  visible(cty_node(form,"kb2912_cty_traits_scroll_hint",old,b),total>view+1.f,b);
 }
 return changed;
}
