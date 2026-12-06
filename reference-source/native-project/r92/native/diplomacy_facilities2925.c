/* A staffed building has an internal Army, which is separate from the unit
 * occupying its map cell. A friendly last visitor may own that internal Army.
 * Keep real ownership, treaty permissions, terrain and unit collision intact. */
#pragma clang section text=".text2913" rodata=".rodata2913"
typedef unsigned long P;
typedef unsigned U;
static P clean(P p){return p&0x00fffffffffffffful;}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7ul);}
static P ptr(P p,U o){return valid(p)?clean(*(P*)(clean(p)+o)):0;}
static U word(P p,U o){return valid(p)?*(U*)(clean(p)+o):0;}
static int is_facility(P area){
 U type=word(ptr(ptr(area,0xe8),8),4);
 return type==1||type==2||type==5||(type>=13&&type<=18);
}
static U country_id(P kernel,P country,P b){
 return ((U(*)(P,P))(b+0x203cf3c))(kernel,country);
}
static int shared_access(P k,P state,P current,U currentId,P other,P map,U tier,P b){
 if(!valid(other)||ptr(other,0x3e0)!=map)return 0;
 if(clean(current)==other)return 1;
 U id=country_id(k,other,b);
 if(!id||id>=1024)return 0;
 if(id==currentId)return 1; /* separate corps of the same registered polity */
 U grade=((U(*)(P,U,U))(b+0x20484c8))(state,currentId,id);
 return grade>=tier&&grade<=3;
}
/* Return -1 when stock rules apply, 0 to refuse, and 1 for a permitted use.
 * Demolition requires the actual owning city jurisdiction (or a genuinely
 * player-owned standalone cell). Foreign centers cannot be dismantled. */
__attribute__((used)) int diplomacy_facility2925(P a,P current,U demolition,P b){
 if(!is_facility(a))return -1;
 P world=ptr(b,0x37c3ad0),map=ptr(a,0x1d0),state=b+0x39ffa50;
 if(!valid(world)||!valid(map)||ptr(world,0x288)!=map||word(world,0x1f4)!=2||
    *(unsigned char*)(world+0x254)||word(b,0x37c3af0)!=3||
    word(state,0)!=0x31445045||word(state,8)!=1||word(state,0xc)!=word(world,0x1f8))return -1;
 P k=ptr(world,8),mgr=ptr(world,0x290),building=ptr(a,0xe8);
 if(!valid(k)||!valid(mgr)||ptr(a,0x1e0)!=mgr)return 0;
 P acting=clean(((P(*)(P))(b+0x1b74dc))(mgr));
 if(!current)current=acting;
 if(!valid(current)||clean(current)!=acting||ptr(current,0x3e0)!=map)return 0;
 U cid=country_id(k,current,b);
 if(!cid||cid>=1024)return 0;
 if(ptr(a,0x128)||*(unsigned char*)(building+0xb8))return 0;
 P land=ptr(a,0x120),body=ptr(building,0xd8),builder=ptr(body,0x28);
 if(!shared_access(k,state,current,cid,land,map,demolition?3:2,b))return 0;
 if(valid(body)&&word(body,0x44)&&!shared_access(k,state,current,cid,builder,map,demolition?3:2,b))return 0;
 if(!demolition)return 1;
 if(acting!=clean(((P(*)(P))(b+0x1b7578))(mgr))||word(a,0x68))return 0;
 P district=ptr(a,0x18);
 if(!district)return land==acting;
 return ptr(district,0x1d0)==map&&ptr(district,0x120)==acting;
}

/* AI and script-issued orders retain their stock country/team rules. The
 * actual human's queued dismantling command rechecks the same live state as
 * the panel and confirmation after the renderer hands control to Country. */
__attribute__((used)) int diplomacy_facility_order2925(P area,P country,P b){
 if(!is_facility(area))return -1;
 P mgr=ptr(area,0x1e0),world=ptr(b,0x37c3ad0);
 if(!valid(mgr)||!valid(world)||mgr!=ptr(world,0x290)||
    clean(country)!=clean(((P(*)(P))(b+0x1b7578))(mgr)))return -1;
 return diplomacy_facility2925(area,country,1,b);
}
