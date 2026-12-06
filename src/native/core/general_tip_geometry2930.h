#ifndef CW_GENERAL_TIP_GEOMETRY
#define CW_GENERAL_TIP_GEOMETRY
typedef struct {float x,y,w,h;} TipBox;
static float tip_min(float a,float b){return a<b?a:b;}
static float tip_max(float a,float b){return a>b?a:b;}
static int tip_hits(TipBox a,TipBox b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
static TipBox tip_intersect(TipBox a,TipBox b){
 float x=tip_max(a.x,b.x),y=tip_max(a.y,b.y);
 return (TipBox){x,y,tip_max(0,tip_min(a.x+a.w,b.x+b.w)-x),tip_max(0,tip_min(a.y+a.h,b.y+b.h)-y)};
}
/* Fit the scrollable sheet into a real gap between the equipment/skill ribbons and actions. */
static TipBox tip_place(TipBox paper,const TipBox*block,unsigned n,float wantW,float wantH,float ax,float ay){
 float w0=tip_min(paper.w,wantW),h0=tip_min(paper.h,wantH);
 TipBox preferred={tip_max(paper.x,tip_min(ax,paper.x+paper.w-w0)),
                   tip_max(paper.y,tip_min(ay,paper.y+paper.h-h0)),w0,h0};
 int clear=1;for(unsigned i=0;i<n;i++)if(tip_hits(preferred,block[i]))clear=0;
 if(clear&&w0>=120&&h0>=84)return preferred;
 TipBox best={0};float high=-1;
 for(unsigned i=0;i<=n;i++)for(unsigned j=0;j<=n;j++){
  float x=tip_max(paper.x,i?block[i-1].x+block[i-1].w:paper.x);
  float y=tip_max(paper.y,j?block[j-1].y+block[j-1].h:paper.y);
  for(unsigned k=0;k<=n;k++){
   float right=k?block[k-1].x:paper.x+paper.w;
   float w=tip_min(wantW,tip_min(right,paper.x+paper.w)-x),h=tip_min(wantH,paper.y+paper.h-y);
   if(w<120||h<84)continue;
   for(unsigned l=0;l<n;l++)if(x<block[l].x+block[l].w&&block[l].x<x+w&&block[l].y+block[l].h>y)
    h=tip_min(h,block[l].y-y);
   if(h<84)continue;
   float score=w*h/(wantW*wantH)-.000001f*((x-ax)*(x-ax)+(y-ay)*(y-ay))/(wantW+wantH);
   if(score>high){best=(TipBox){x,y,w,h};high=score;}
  }
 }
 return best;
}
#endif
