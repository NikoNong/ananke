#ifndef RENDER_TEXTURE_LEASE124_H
#define RENDER_TEXTURE_LEASE124_H
/* Release one caller-owned reference on the render thread. The original
 * graphics queue borrows Texture pointers until Flush, rather than retaining
 * them. The graphics object and its context must still be valid here. */
void render_texture_release124(unsigned long graphics,unsigned long texture);
#endif
