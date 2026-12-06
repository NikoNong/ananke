/* Read-only map-content compatibility. This file never edits an Area, World,
 * route table or saved receipt. Data comes from reviewed issued/new BTLs. */
#include "map_victory_bindings2937.h"
typedef unsigned (*MapCityNameReader2937)(void *, unsigned);

/* Return 1 for old, 2 for relocated, 0 for missing/ambiguous identity. Current
 * ownership, army presence and building HP do not identify a map generation. */
static unsigned map_city_location2937(const MapMovedCity2937 *m,
                                      MapCityNameReader2937 read, void *context){
 unsigned old=read(context,m->oldGuard)==m->name;
 unsigned now=read(context,m->newGuard)==m->name;
 return old==now?0:(old?1:2);
}

/* Resolve a published goal to the actual persisted city in this World. A
 * destroyed or ambiguous known city must not silently select another target. */
static int map_goal_tile2937(unsigned era,unsigned published,
                            MapCityNameReader2937 read,void *context,unsigned *out){
 for(unsigned i=0;i<sizeof(map_moved_cities2937)/sizeof(*map_moved_cities2937);i++){
  const MapMovedCity2937 *m=map_moved_cities2937+i;
  if(m->era!=era||m->oldTile!=published)continue;
  unsigned where=map_city_location2937(m,read,context);
  if(!where)return 0;
  *out=where==1?m->oldTile:m->newTile;return 1;
 }
 *out=published;return 1;
}

/* Existing opening ownership is kept in the original route table. Translate
 * only a confirmed live city back to its original published lookup key. */
static int map_opening_tile2937(unsigned era,unsigned live,
                               MapCityNameReader2937 read,void *context,unsigned *out){
 for(unsigned i=0;i<sizeof(map_moved_cities2937)/sizeof(*map_moved_cities2937);i++){
  const MapMovedCity2937 *m=map_moved_cities2937+i;
  if(m->era!=era||(live!=m->oldTile&&live!=m->newTile))continue;
  unsigned where=map_city_location2937(m,read,context);
  if(!where||live!=(where==1?m->oldTile:m->newTile))return 0;
  *out=m->oldTile;return 1;
 }
 *out=live;return 1;
}

/* New cities have never appeared in the issued opening table. A matching
 * positive persisted name is required; a player-built city on an old blank
 * tile must not be counted as a captured foreign opening city. Return the
 * original zero-based roster actor, then read its polity from that route's
 * existing OpeningActor array rather than from today's country flag/owner. */
static int map_added_opening_actor2937(unsigned era,unsigned live,
                                      MapCityNameReader2937 read,void *context,unsigned *actor){
 for(unsigned i=0;i<sizeof(map_added_cities2937)/sizeof(*map_added_cities2937);i++){
  const MapAddedCity2937 *c=map_added_cities2937+i;
  if(c->era!=era||c->tile!=live)continue;
  if(read(context,c->tile)!=c->name)return 0;
  *actor=c->actor;return 1;
 }
 return 0;
}
