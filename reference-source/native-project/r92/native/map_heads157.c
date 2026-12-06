/* Only the four authored map badges use a static face crop. Full portraits
 * and animation meshes retain their existing assets, renderer and cache. */
typedef unsigned long A;
typedef unsigned U;
extern A ui_base50(void);
static A ptr(A p,U off){return *(A*)(p+off)&0x00fffffffffffffful;}
static int equal(const char*a,const char*b){for(U i=0;i<32;i++){if(a[i]!=b[i])return 0;if(!a[i])return 1;}return 0;}
/* R177P（界面 P）：美术专用地图头像优先。文件 image/mapheads/ew7dyn_3276N.png（content.apk 的
 * assets/image/mapheads/，由 r177/mapheads177.py 在构建时从 project/r177/mapheads/ 打包）。
 * 与原版 tacticalmap 头像同规格：50×50、圆形 alpha 已烘在图里、非预乘 RGBA。解码结果必须是
 * 50×50 RGBA（格式 1），否则当作没有，继续下面的立绘裁图。像素原样复制，不再加遮罩或缩放。 */
static int dedicated177(A b,A destination,U which){
 char path[]="image/mapheads/ew7dyn_32760.png";path[26]='0'+which;
 U bytes=0;A raw=((A(*)(const char*,U*))(b+0x17a3dfc))(path,&bytes);
 if(!raw)return 0;
 A source_words[8]={0};A source=(A)source_words;
 ((void(*)(A))(b+0x176c48))(source);
 int ok=bytes>=8u&&bytes<4u*1024u*1024u&&((int(*)(A,A,U))(b+0x17742c))(source,raw,bytes);
 ((void(*)(A))(b+0x1580f0))(raw);
 U width=*(U*)(source+0x24),height=*(U*)(source+0x28),format=*(U*)(source+0x1c);
 A pixels=ptr(source,0x10),out=0;
 if(ok&&pixels&&format==1&&width==50&&height==50&&*(U*)(source+0x18)>=10000u){
  out=((A(*)(U))(b+0x15c190))(10000);
  if(out){
   const unsigned char *src=(const void*)pixels;unsigned char *dst=(void*)out;
   for(U i=0;i<10000u;i++)dst[i]=src[i];
   A previous=*(A*)(destination+0x10);if(previous)((void(*)(A))(b+0x161e70))(previous);
   *(A*)(destination+0x10)=out;*(U*)(destination+0x18)=10000;*(U*)(destination+0x1c)=1;
   *(U*)(destination+0x24)=50;*(U*)(destination+0x28)=50;
   *(float*)(destination+0x2c)=1.f;*(unsigned char*)(destination+0x30)=0;
  }
 }
 ((void(*)(A))(b+0x176c88))(source);
 return out!=0;
}
int map_head157(A destination,U index){
 A b=ui_base50();U count=*(U*)(b+0x1ea34ac);
 A registry=ptr(b+0x1ea34b0,0);
 if(!registry||count>128||index>=count)return 0;
 const char *name=(const char*)(registry+index*0x1c0ul);
 static const char names[][16]={"ew7dyn_32760","ew7dyn_32761","ew7dyn_32762","ew7dyn_32763"};
 /* x, y, square side in the normalized 560-pixel card portrait. */
 static const U crops[4][3]={{192,28,240},{165,26,244},{158,24,258},{171,25,244}};
 U which=4;for(U i=0;i<4;i++)if(equal(name,names[i])){which=i;break;}
 if(which==4)return 0;
 if(dedicated177(b,destination,which))return 1;  /* R177P */
 char path[]="image/generalphoto/ew7dyn_32760.png";path[30]='0'+which;
 U bytes=0;A raw=((A(*)(const char*,U*))(b+0x17a3dfc))(path,&bytes);
 if(!raw)return 0;
 A source_words[8]={0};A source=(A)source_words;
 ((void(*)(A))(b+0x176c48))(source);
 int ok=bytes<16u*1024u*1024u&&((int(*)(A,A,U))(b+0x17742c))(source,raw,bytes);
 ((void(*)(A))(b+0x1580f0))(raw);
 U width=*(U*)(source+0x24),height=*(U*)(source+0x28),format=*(U*)(source+0x1c);
 A pixels=ptr(source,0x10),out=0;
 if(ok&&pixels&&format==1&&width==560&&height==560&&*(U*)(source+0x18)>=width*height*4u){
  out=((A(*)(U))(b+0x15c190))(10000);
  if(out){
   unsigned char *dst=(void*)out,*src=(void*)pixels;const U *crop=crops[which];
   /* Four-by-four coverage resolves the small circular boundary and avoids
    * sampling transparent atlas padding as part of the character's shoulders. */
   for(U y=0;y<50;y++)for(U x=0;x<50;x++){
    U sums[4]={0},a_sum=0;
    for(U sy=0;sy<4;sy++)for(U sx=0;sx<4;sx++){
     int dx=(int)(x*8+sx*2+1)-200,dy=(int)(y*8+sy*2+1)-200;
     if(dx*dx+dy*dy>192*192)continue;
     U xx=crop[0]+((x*8+sx*2+1)*crop[2])/400;
     U yy=crop[1]+((y*8+sy*2+1)*crop[2])/400;
     unsigned char *p=src+4*(yy*width+xx);U a=p[3];
     for(U c=0;c<3;c++)sums[c]+=p[c]*a;a_sum+=a;
    }
    U at=4*(y*50+x);for(U c=0;c<3;c++)dst[at+c]=a_sum?(sums[c]+a_sum/2)/a_sum:0;
    dst[at+3]=(a_sum+8)/16;
   }
   /* An owning pointer must reach free unchanged. Removing Android's
    * allocation tag is valid for address comparisons, not for deallocation. */
   A previous=*(A*)(destination+0x10);if(previous)((void(*)(A))(b+0x161e70))(previous);
   *(A*)(destination+0x10)=out;*(U*)(destination+0x18)=10000;*(U*)(destination+0x1c)=1;
   *(U*)(destination+0x24)=50;*(U*)(destination+0x28)=50;
   *(float*)(destination+0x2c)=1.f;*(unsigned char*)(destination+0x30)=0;
  }
 }
 ((void(*)(A))(b+0x176c88))(source);
 return out!=0;
}
