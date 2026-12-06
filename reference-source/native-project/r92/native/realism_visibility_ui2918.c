/* Player presentation only. Never replace or mutate the simulation's Area
 * unit pointers, current country, targets, or visibility masks. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "realism_visibility_ui2918.h"
#include "vision2918.h"
#include "difficulty2918.h"
#include "faction_details2913.h"
#include "campaign_mission2922.h"
typedef unsigned long P;
static P clean(P p){return p&0x00fffffffffffffful;}
static P raw(P p,unsigned o){return p?*(P*)(clean(p)+o):0;}
static P ptr(P p,unsigned o){return clean(raw(p,o));}
static unsigned word(P p,unsigned o){return p?*(unsigned*)(clean(p)+o):0;}
static P kernel2918(P b){return ((P(*)(void))(b+0x1dcb3c))();}
/* Keep the complete original/author GetPlayer path. PlayerCountryID is a
 * conquest setup property, and is not a reliable identity in every campaign.
 * CountryManager+0x48 is the current turn and is deliberately never read. */
static P player2918(P k,P b){
 if(!k)return 0;
 P manager=((P(*)(P,const char*))(b+0x1dd674))(k,"Country");
 return manager?((P(*)(P))(b+0x1b7578))(manager):0;
}
P realism_visibility_ui_player2918(P b){return player2918(kernel2918(b),b);}
int realism_visibility_ui_area2918(P area,P b){
 if(!vision2918_active(b))return 1;
 return vision2918_visible(player2918(kernel2918(b),b),clean(area),b);
}
int realism_visibility_ui_army2918(P army,P b){
 if(!vision2918_active(b))return 1;
 return army&&realism_visibility_ui_area2918(ptr(army,0xd0),b);
}
P realism_visibility_ui_getarmy2918(P area,P b){
 return area&&realism_visibility_ui_area2918(area,b)?*(P*)(clean(area)+0x128):0;
}
int realism_visibility_ui_panel2918(P panel,int id,P b){
 if(id<0||!vision2918_active(b))return id;
 P map=raw(panel,0x138);
 P area=map?clean(((P(*)(P,int))(b+0x1b9948))(map,id)):0;
 return realism_visibility_ui_area2918(area,b)?id:-1;
}
static void clear_selection2918(P scene,P b){
 P map=raw(scene,0x2b8),panel=raw(scene,0x2e0);
 if(map&&ptr(map,0x60))((void(*)(P))(b+0x1e9af0))(scene);
 if(panel)((void(*)(P,int))(b+0x1ce7a8))(panel,-1);
}
static void observation_hint2918(P scene,P b){
 P k=raw(scene,8);if(!k)return;
 unsigned char args[0x130] __attribute__((aligned(16)));
 ((void(*)(void*))(b+0x36c8d8))(args);
 P tip=((P(*)(P,const char*,void*))(b+0x1df654))(k,"SceneTip",args);
 ((void(*)(void*))(b+0x36c944))(args);
 if(tip){
  int width=(int)word(k,0x58),height=(int)word(k,0x5c);
  ((void(*)(P,const char*,int,int,int,int,int))(b+0x25dff4))(tip,
   "当前不在视野内。浅雾为已探索地形，深雾为未知；敌军只显示当前观察。",width/2-250,height/2,1,500,80);
 }
}
/* The stock selected-unit search (1ba330..354) retains a 20-byte predecessor
 * record per tile. Reuse that exact movement tree, including terrain costs and
 * the current movement budget. A hidden tile never becomes an attack target. */
static int unseen_hostile(P tile,P owner,P b){
 P other=ptr(tile,0x128),otherOwner=ptr(other,0x28);
 return other&&otherOwner&&otherOwner!=owner&&(int)word(other,0x44)>0&&
        ((int(*)(P,P))(b+0x205310))(owner,otherOwner)&&!vision2918_visible(owner,tile,b);
}
/* A hostile screen can stop the native reachability search before it ever
 * writes a predecessor for the requested hex. Follow the clicked direction
 * on the real hex graph. Advance only if every prior landing is in the stock
 * reachable set; an impassable empty cell never becomes movement. */
static int blocked_approach(P map,P start,P target,P army,P owner,P b){
 int from=(int)word(start,8),to=(int)word(target,8);
 int (*distance)(P,int,int)=(void*)(b+0x1bc1bc);
 int left=distance(map,from,to);
 if(left<=0||left>(int)word(army,0x4c))return -1;
 P current=start;
 long x0=(int)word(start,0xc),y0=(int)word(start,0x10);
 long dx=(int)word(target,0xc)-x0,dy=(int)word(target,0x10)-y0;
 while(left>0){
  long error=0;P next=0;
  for(unsigned d=0;d<6;d++){
   P adjacent=ptr(current,0x20+8*d);
   if(!adjacent||!*(unsigned char*)(adjacent+0x14)||ptr(adjacent,0x1d0)!=clean(map))continue;
   if(distance(map,(int)word(adjacent,8),to)!=left-1)continue;
   long cross=((int)word(adjacent,0xc)-x0)*dy-((int)word(adjacent,0x10)-y0)*dx;
   if(cross<0)cross=-cross;
   if(!next||cross<error||(cross==error&&word(adjacent,8)<word(next,8))){next=adjacent;error=cross;}
  }
  if(!next)return -1;
  if(unseen_hostile(next,owner,b))return current==start?-1:(int)word(current,8);
  if(ptr(next,0x128)||!((int(*)(P,int))(b+0x1bba40))(map,(int)word(next,8)))return -1;
  current=next;left--;
 }
 return -1;
}
static int blind_destination(P scene,P map,P area,int target,P b){
 P selected=ptr(map,0x60),army=ptr(selected,0x128),manager=raw(scene,0x2c0);
 if(!selected||!army||!manager||!area||!*(unsigned char*)(area+0x14)||
    ptr(army,0xd0)!=selected||(int)word(army,0x44)<=0||(int)word(army,0x4c)<=0||
    ptr(selected,0x138)||ptr(selected,0x140)||(int)word(map,0x10c)>0||
    *(int*)(b+0x16cf014)!=0||*(unsigned char*)(clean(map)+0x108))return -1;
 P owner=ptr(army,0x28),human=clean(((P(*)(P))(b+0x1b7578))(manager));
 if(!human||owner!=human||
    clean(((P(*)(P))(b+0x1b74dc))(manager))!=owner)return -1;
 unsigned count=word(map,0x150),w=word(map,0x178),h=word(map,0x17c);
 P search=ptr(map,0xa0),records=ptr(search,0x30);
 unsigned source=word(selected,8);
 if(!count||count>49152||!w||!h||w>49152/h||w*h!=count||
    source>=count||(unsigned)target>=count||!records||ptr(search,0)!=clean(map)||
    word(search,8)!=source||!*(unsigned char*)(records+source*20+16))return -1;
 if(!*(unsigned char*)(records+(unsigned)target*20+16))return blocked_approach(map,selected,area,army,owner,b);
 /* Walking backwards covers the whole route before returning a destination.
  * A previously unseen live hostile clips it to its immediate predecessor.
  * Malformed/cyclic routes fail closed; no movement/visibility state is written. */
 int cursor=target,landing=target;
 for(unsigned steps=0;steps<count&&cursor!=(int)source;steps++){
  P record=records+(unsigned)cursor*20;
  if(!*(unsigned char*)(record+16))return -1;
  int prev=*(int*)record;
  if((unsigned)prev>=count||prev==cursor)return -1;
  P tile=clean(((P(*)(P,int))(b+0x1b9948))(map,cursor));
  if(!tile||ptr(tile,0x1d0)!=clean(map))return -1;
  if(unseen_hostile(tile,owner,b))landing=prev;
  cursor=prev;
 }
 if(cursor!=(int)source||landing==(int)source)return -1;
 P tile=clean(((P(*)(P,int))(b+0x1b9948))(map,landing));
 if(!tile||ptr(tile,0x128)||!((int(*)(P,int))(b+0x1bba40))(map,landing))return -1;
 return landing;
}
int realism_visibility_ui_click2918(P scene,int id,P b){
 if(faction_battle_modal2922(scene,b)||campaign_mission_modal2922(scene,b))return 0;
 if(id<0||!vision2918_active(b))return 1;
 P map=raw(scene,0x2b8),area=map?clean(((P(*)(P,int))(b+0x1b9948))(map,id)):0;
 if(realism_visibility_ui_area2918(area,b))return 1;
 int landing=blind_destination(scene,map,area,id,b);
 if(landing>=0)return landing==id?1:landing+2;
 /* Unobserved unit inspection, card targets and out-of-range clicks receive
  * the same generic response. Movement goes through the stock click path. */
 clear_selection2918(scene,b);observation_hint2918(scene,b);return 0;
}
__attribute__((used)) void realism_visibility_manager_tick2918(P k,P b){
 if(!vision2918_active(b)||!k)return;
 P scene=((P(*)(P,const char*))(b+0x1df63c))(k,"SceneBattle");
 if(!scene||ptr(scene,0)!=b+0x8c1178||ptr(scene,8)!=clean(k))return;
 P selected=ptr(ptr(scene,0x2b8),0x60);
 if(selected&&!realism_visibility_ui_area2918(selected,b))clear_selection2918(scene,b);
}
/* This overlay includes live city defense HP and troop marks; the separate
 * building model at 1fc1dc remains public, even when the overlay is hidden. */
int realism_visibility_ui_city2918(P city,P b){
 return !vision2918_active(b)||realism_visibility_ui_area2918(ptr(city,0),b);
}

/* Authored map effects, observation fog and order markers keep their native draw order. */
extern P ui_base50(void);
#include "move_presentation2926.inc"
/* The two presentation layers share one decision while a human observer
 * is binding. Ordinary campaigns and other render maps remain unrestricted. */
int fog_observer2926(VisionFrame2925*view,P map,P b){
 if(vision_frame_begin2925(view,map,b))return 1;
 if(!vision2918_active(b))return 0;
 P kernel=kernel2918(b);
 P world=kernel?((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle"):0;
 return map&&ptr(world,0x288)==clean(map)?-1:0;
}
#include "frontier_fog2926.inc"

__attribute__((used)) void realism_visibility_map2922(P renderer){
 P b=ui_base50();((void(*)(P))(b+0x58005a0))(renderer);
 if(!renderer)return;
 fog_pass2922(renderer,b);
 move_pass2926(renderer,b);
}
