/* UI sizing is a local display preference, separate from map zoom and HQ saves. */
static Ui50 *scale_state2930(A b) {
 Ui50 *u=(Ui50 *)(b+UI50_OFFSET);
 return u->magic==UI50_MAGIC&&u->version==UI50_VERSION?u:0;
}
static unsigned scale_percent2930(A b) {
 Ui50 *u=scale_state2930(b);
 if(!u)return 100;
 if(!u->uiPercent2930){
  unsigned record[3]={0,0,0},pct=100;
  A f=((A(*)(const char *,const char *))(b+0x1757438))("cw-ui-size2930.cfg","rb");
  if(f){
   A n=((A(*)(void *,A,A,A))(b+0x15f3d0))(record,1,sizeof(record),f);
   int closed=((int(*)(A))(b+0x163740))(f);
   if(!closed&&n==sizeof(record)&&record[0]==0x33554943u&&record[1]>=80&&record[1]<=120&&
      record[1]%10==0&&record[2]==(record[0]^record[1]))pct=record[1];
  }
  u->uiPercent2930=pct;
 }
 return u->uiPercent2930;
}
int ui_scale_store2930(A b,unsigned pct) {
 Ui50 *u=scale_state2930(b);
 if(!u||pct<80||pct>120||pct%10)return 0;
 if(scale_percent2930(b)==pct)return 1;
 const unsigned signature=0x33554943u,record[3]={signature,pct,signature^pct};
 const char *temporary="cw-ui-size2930.tmp",*destination="cw-ui-size2930.cfg";
 A f=((A(*)(const char*,const char*))(b+0x1757438))(temporary,"wb");
 if(!f)return 0;
 A n=((A(*)(const void*,A,A,A))(b+0x160820))(record,1,sizeof(record),f);
 int flushed=((int(*)(A))(b+0x161930))(f),fd=((int(*)(A))(b+0x161220))(f);
 long synced=fd<0?-1:((long(*)(long))(b+0x175a46c))((long)fd);
 int closed=((int(*)(A))(b+0x163740))(f);
 if(n!=sizeof(record)||flushed||synced||closed||
    !((int(*)(const char *,const char *))(b+0x17582fc))(temporary,destination))return 0;
 u->uiPercent2930=pct;return 1;
}
unsigned ui_scale_value2930(A b){return scale_percent2930(b);}
static void ui_scale_paint2930(A f,A b,int error) {
 A lab=find165(b,f,"lbl_ui_size2930");if(!lab)return;
 int zh=*(unsigned char*)(b+JL_PLATE_LANG110)!=2;
 const char *name=zh?"界面大小 ":"UI size ";
 char buf[45];unsigned n=0;
 while(*name)buf[n++]=*name++;
 unsigned pct=scale_percent2930(b);
 if(pct>=100)buf[n++]='1';
 buf[n++]=(char)('0'+pct/10%10);buf[n++]='0';buf[n++]='%';buf[n]=0;
 const char *text=error?(zh?"保存失败":"Save failed"):buf;
 ((void(*)(A,const char*))(b+0x2eb5b4))(lab,text);
 A restore=find165(b,f,"lbl_ui_default2930");
 if(restore)((void(*)(A,const char*))(b+0x2eb5b4))(restore,zh?"默认":"Reset");
}
void ui_scale_show2930(A f,A b,int error){if(f)ui_scale_paint2930(f,b,error);}
typedef struct {
 A kernel;int width,height;float insets[4],density;
} UiCanvas2930;
/* The map uses the projection at +0x58/+0x5c. Only the temporary GUI
 * dimensions and safe margins change while this one GUI operation runs. */
static void enter_ui_canvas2930(UiCanvas2930 *saved,A form,A b) {
 if(!form||!sheet165(form,b)||named165(form,"form_group_rank")||named165(form,"form_group_nobility"))return;
 Ui50 *u=scale_state2930(b);if(!u||u->inUiScale2930)return;
 unsigned pct=scale_percent2930(b);if(pct==100)return;
 A k=clean(((A(*)(void))(b+0x1dcb3c))());if(!k)return;
 int w=*(int*)(k+0x68),h=*(int*)(k+0x6c);float d=*(float*)(k+0x9c);
 if(w<160||w>32768||h<160||h>32768||!(d>=.25f&&d<=2.f))return;
 saved->kernel=k;saved->width=w;saved->height=h;saved->density=d;
 float q=(float)pct/100.f;
 *(int*)(k+0x68)=(int)((float)w/q+.5f);*(int*)(k+0x6c)=(int)((float)h/q+.5f);
 for(unsigned j=0;j<4;j++){float *margin=(float*)(k+0x70)+j;saved->insets[j]=*margin;*margin/=q;}
 *(float*)(k+0x9c)=d*q;u->inUiScale2930=1;
}
static void leave_ui_canvas2930(UiCanvas2930 *saved,A b) {
 A k=saved->kernel;if(!k)return;
 *(int*)(k+0x68)=saved->width;*(int*)(k+0x6c)=saved->height;
 for(unsigned j=0;j<4;j++)*((float*)(k+0x70)+j)=saved->insets[j];
 *(float*)(k+0x9c)=saved->density;
 ((Ui50*)(b+UI50_OFFSET))->inUiScale2930=0;
}
