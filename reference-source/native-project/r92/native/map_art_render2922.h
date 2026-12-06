#ifndef MAP_ART_RENDER2922_H
#define MAP_ART_RENDER2922_H
#include "map_art2922.h"
/* Separate from the label-reset region. No save data, no world-size heap. */
#define MAP_ART2922_RENDER_OFFSET 0xe000ul
typedef struct {
 MapArtU2922 magic,active,attempted,valid;
 MapArtPtr2922 gfx,context_programs[2];
 MapArtU2922 context_ids[2];
 MapArtPtr2922 original[5],replacement[5],get_program_iv;
 MapArtU2922 scopes,binds,failures,reserved;
 MapArtPtr2922 political,outline;
} MapArtRender2922;
void map_art_layer_draw2922(MapArtPtr2922,MapArtPtr2922,int,int,int,int,MapArtPtr2922,MapArtPtr2922);
void map_art_surface_draw2922(MapArtPtr2922);
void map_art_shader_bind2922(MapArtPtr2922,MapArtPtr2922);
void map_art_shader_index2922(MapArtPtr2922,unsigned);
#endif
