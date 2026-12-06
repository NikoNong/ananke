#ifndef MAP_ART2922_H
#define MAP_ART2922_H
typedef unsigned long MapArtPtr2922;
typedef unsigned MapArtU2922;
#define MAP_ART2922_CANDIDATES 768u
#define MAP_ART2922_LABELS 192u
#define MAP_ART2922_HISTORY 1024u
typedef struct {
 MapArtPtr2922 text;
 float x,y,w,h,target,alpha;
 MapArtU2922 id,rank,admitted;
} MapArtCandidate2922;
typedef struct {MapArtU2922 key,stamp;float alpha;MapArtU2922 used;} MapArtHistory2922;
typedef struct {
 MapArtU2922 magic,frame,count,accepted,drawn,rejected,overflow,initialized;
 MapArtPtr2922 renderer,map,grid,clock_ms;
 float zoom,left,top,width,height;
 MapArtU2922 accepted_index[MAP_ART2922_LABELS];
 MapArtCandidate2922 candidates[MAP_ART2922_CANDIDATES];
 MapArtHistory2922 history[MAP_ART2922_HISTORY];
} MapArtState2922;
void map_art_layout2922(MapArtState2922*,float);
int map_art_labels2922(MapArtPtr2922);
#endif
