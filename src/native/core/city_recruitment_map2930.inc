/* The regular jurisdiction layer already owns the solid-color pipeline and
 * hex geometry. This temporary selection uses the same quad submission. */
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
#include "city_recruitment_tags2930.h"
extern P city_recruit_marked_center2930(P map,P kernel,P b);

static const signed char cr_hex2930[6][2]={{18,-32},{36,0},{18,32},{-18,32},{-36,0},{-18,-32}};
static int cr_side2930(int dx,int dy,int world_span){
    if(world_span>0){if(dx>54)dx-=world_span;else if(dx< -54)dx+=world_span;}
    if(dx==54)return dy==-32?0:dy==32?1:-1;
    if(dx==0)return dy==64?2:dy==-64?5:-1;
    if(dx== -54)return dy==32?3:dy==-32?4:-1;
    return -1;
}
static __attribute__((noinline,minsize)) void cr_hex_band2930(P gfx,int x,int y,unsigned side,float width,float zoom,float scale,U color,P b){
    unsigned j=(side+1)%6;
    float ax=(float)cr_hex2930[side][0]*scale,ay=(float)cr_hex2930[side][1]*scale;
    float bx=(float)cr_hex2930[j][0]*scale,by=(float)cr_hex2930[j][1]*scale;
    float nx=ax+bx,ny=ay+by;
    float inv=(nx==0.f?.015625f:.015934f)/(zoom*scale);
    float line[6]={x+(ax+bx)*.5f,y+(ay+by)*.5f,(bx-ax)*.5f,(by-ay)*.5f,nx*inv,ny*inv};
    district_band2926(gfx,line,width,color,color,b);
}
static __attribute__((noinline,minsize)) void cr_hex_fill2930(P gfx,int x,int y,U color,P b){
    DistrictVertex2925 v[6];
    for(unsigned i=0;i<6;i++)v[i]=(DistrictVertex2925){x+cr_hex2930[i][0],y+cr_hex2930[i][1],0,color,0,0};
    DistrictVertex2925 second[4]={v[0],v[3],v[4],v[5]};
    ((void(*)(P,const DistrictVertex2925*))(b+0x174dd0))(gfx,v);
    ((void(*)(P,const DistrictVertex2925*))(b+0x174dd0))(gfx,second);
}
static __attribute__((noinline,minsize)) void cr_cross2930(P gfx,int x,int y,float zoom,P b){
    float line[6]={x+16.f,y-16.f,4.5f,4.5f,-.7071f/zoom,.7071f/zoom};
    district_band2926(gfx,line,2.f,0xff403eadu,0xff403eadu,b);
    line[3]=-4.5f;line[4]=.7071f/zoom;
    district_band2926(gfx,line,2.f,0xff403eadu,0xff403eadu,b);
    line[0]=x+12.f;line[1]=y-20.f;line[2]=1.75f;line[3]=-1.75f;
    district_band2926(gfx,line,1.f,0xff94c4e2u,0xff94c4e2u,b);
    line[1]=y-12.f;line[3]=1.75f;line[4]=-.7071f/zoom;
    district_band2926(gfx,line,1.f,0xff94c4e2u,0xff94c4e2u,b);
}
static P cr_district_center2930(P area,P center){return area==center?center:edge_ptr2925(area,0x18);}
static int cr_map_site2930(P a,P center){
    P building=edge_ptr2925(a,0xe8),cfg=edge_ptr2925(building,8);
    if(!cfg||edge_ptr2925(a,0x120)!=edge_ptr2925(center,0x120))return 0;
    unsigned type=word(cfg,4);return a==center?type==9:(type==1||type==2||type==3||type==18);
}
static __attribute__((noinline,minsize)) unsigned cr_map_role2930(P a){
    P cfg=edge_ptr2925(edge_ptr2925(a,0xe8),8);if(!cfg)return 0;
    U kind=word(cfg,4);
    return kind==9?1u:kind==1?2u:kind==2?3u:kind==3?4u:kind==18?7u:0u;
}
static void cr_tag_add2930(CRTags2930 *tags,P area,unsigned role){
    int x=(int)word(area,0xc),y=(int)word(area,0x10);
    for(unsigned i=0;i<tags->count;i++)if(tags->spot[i].x==x&&tags->spot[i].y==y)return;
    if(tags->count<CR_TAGS2930)tags->spot[tags->count++]=(CRTag2930){x,y,(int)role};
}
static __attribute__((noinline)) void cr_draw_district2930(P gfx,const DistrictEdges2925 *s,const P *vector,U tiles,P center,
                                 P primitive,float zoom,VisionFrame2925 *vision,int fog,int *begun,CRTags2930 *tags,P selected,P b){
    tags->center_x=(int)word(center,0xc);tags->center_y=(int)word(center,0x10);
    if(selected&&cr_district_center2930(selected,center)==center&&cr_map_site2930(selected,center)&&
       (!fog||vision_frame_visible2925(vision,selected)))cr_tag_add2930(tags,selected,cr_map_role2930(selected));
    for(U at=0;at<tiles;at++){
        P a=district_cell2925(s,vector,at);
        if(!a||cr_district_center2930(a,center)!=center||(fog&&!vision_frame_visible2925(vision,a)))continue;
        if(!*begun){
            ((void(*)(P,P))(b+0x4bd4ad4))(gfx,primitive);
            ((void(*)(P,U))(b+0x173448))(gfx,2u);*begun=1;
        }
        int x=(int)word(a,0xc),y=(int)word(a,0x10);unsigned internal=0;
        cr_hex_fill2930(gfx,x,y,0x287fbadbu,b);
        for(U d=0;d<6;d++){
            P near=edge_ptr2925(a,0x20+8*d);if(!near)continue;
            P owner=cr_district_center2930(near,center);
            if(owner!=center){
                if(owner&&cr_map_role2930(near)>1&&(!fog||vision_frame_visible2925(vision,near)))cr_tag_add2930(tags,near,0);
                continue;
            }
            int side=cr_side2930((int)word(near,0xc)-x,(int)word(near,0x10)-y,s->width*54);
            if(side>=0)internal|=1u<<(unsigned)side;
        }
        for(U d=0;d<6;d++)if(!(internal&(1u<<d)))cr_hex_band2930(gfx,x,y,d,1.8f,zoom,1.f,0xf58acbeaU,b);
        if(cr_map_site2930(a,center)){
            if(edge_ptr2925(a,0x128))cr_cross2930(gfx,x,y,zoom,b);
            else for(U d=0;d<6;d++)cr_hex_band2930(gfx,x,y,d,1.35f,zoom,.78f,0xec85c95aU,b);
        }
    }
}
extern void city_recruit_tags2930(P map,P kernel,const CRTags2930 *tags,P b);
extern P city_recruit_card_sprite2930(P map,P center,P kernel,P b);

static int cr_ghost_quad2930(DistrictVertex2925 quad[4],const DistrictVertex2925 src[4],int x,int y){
    float left=src[0].x,right=left,top=src[0].y,bottom=top;
    for(U i=1;i<4;i++){
        if(src[i].x<left)left=src[i].x;
        if(src[i].x>right)right=src[i].x;
        if(src[i].y<top)top=src[i].y;
        if(src[i].y>bottom)bottom=src[i].y;
    }
    float width=right-left,height=bottom-top;
    if(!(width>0.f&&height>0.f&&width<=8192.f&&height<=8192.f))return 0;
    float zoom=58.f/(width>height?width:height);
    for(U i=0;i<4;i++){
        quad[i]=src[i];
        quad[i].x=(src[i].x-left-width*.5f)*zoom+x;
        quad[i].y=(src[i].y-bottom)*zoom+y+13.f;
        quad[i].z=0;
        quad[i].color=(src[i].color&0xffffffu)|0x84000000u;
    }
    return 1;
}
static __attribute__((noinline)) void cr_draw_card2930(P gfx,P map,P center,P kernel,
                                                        VisionFrame2925 *vision,int fog,P b){
    P area=edge_ptr2925(map,0x60);
    if(!area||cr_district_center2930(area,center)!=center||!cr_map_site2930(area,center)||
       edge_ptr2925(area,0x128)||(fog&&!vision_frame_visible2925(vision,area)))return;
    P sprite=city_recruit_card_sprite2930(map,center,kernel,b),tex=edge_ptr2925(sprite,0x18);
    if(!sprite||!tex)return;
    P program=state(b)->original[0];
    if(!program||((P(*)(P,P))(b+0x4bd4000))(gfx,program)!=program)return;
    DistrictVertex2925 q[4];const DistrictVertex2925 *src=(const void*)(sprite+0x50);
    if(!cr_ghost_quad2930(q,src,(int)word(area,0xc),(int)word(area,0x10)))return;
    P prev=edge_ptr2925(gfx,0x80),previousTexture=edge_ptr2925(gfx,0x50);U blend=word(gfx,0x48);
    ((void(*)(P,P))(b+0x4bd4ad4))(gfx,program);
    ((void(*)(P,U))(b+0x173448))(gfx,2u);
    ((void(*)(P,P))(b+0x1735bc))(gfx,tex);
    ((void(*)(P,const DistrictVertex2925*))(b+0x174dd0))(gfx,q);
    ((void(*)(P,P))(b+0x1735bc))(gfx,previousTexture);
    ((void(*)(P,U))(b+0x173448))(gfx,blend);
    ((void(*)(P,P))(b+0x4bd4ad4))(gfx,prev);
}
#pragma clang section text=".text147" rodata=".rodata147"
