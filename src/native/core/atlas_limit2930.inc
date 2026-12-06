/* Full source artwork stays registered. Only the GPU copy of a 65001–65025
 * atlas may need fewer texels. The game keeps design and storage dimensions
 * separately, as it already does for density-aware standalone textures. */
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
#include "atlas_dimensions2930.h"

static A portrait_texture2930(A graphics, const char *name){
    static const char root[] = "ew7_visuals/source/spine/Crownless";
    if (!name || name[0] != 'e' || !prefix(name, root))
        return texture_stock149(graphics, name);
    const char *number = name + sizeof(root) - 1;
    unsigned id = 0;
    for (unsigned i = 0; i < 5; i++) {
        unsigned digit = (unsigned)(number[i] - '0');
        if (digit > 9) return texture_stock149(graphics, name);
        id = id * 10 + digit;
    }
    if (id < 65001 || id > 65025 || !prefix(number + 5, ".png") || number[9])
        return texture_stock149(graphics, name);
    int maximum = 0;
    ((void(*)(unsigned,int*))(ui_base50() + 0x15c580))(0x0d33, &maximum);
    unsigned w = portrait_atlas_dimensions2930[id - 65001][0];
    unsigned h = portrait_atlas_dimensions2930[id - 65001][1];
    if (maximum <= 0 || (w <= (unsigned)maximum && h <= (unsigned)maximum))
        return texture_stock149(graphics, name);
    unsigned width = w, height = h, level = 0;
    do {
        width /= 2;
        height /= 2;
        level++;
    } while ((width > (unsigned)maximum || height > (unsigned)maximum) && level < 6);
    if (width > (unsigned)maximum || height > (unsigned)maximum) return 0;
    char path[] = "ew7_visuals/source/spine/l0/Crownless65000.png";
    path[sizeof("ew7_visuals/source/spine/l")-1] = (char)('0' + level);
    for (unsigned i=0; i<5; i++) path[sizeof("ew7_visuals/source/spine/l0/Crownless")-1+i] = number[i];
    A result = texture_stock149(graphics, path);
    if (!result) return 0;
    unsigned *design = (unsigned*)(result + 0x10);
    /* Stock may return a previously loaded texture. Only this private path
     * carries the CMP source's design size; +0x18/+0x1c and its GL allocation
     * stay at the selected physical resolution. Failed/missing loads remain
     * eligible for the game's static fallback. */
    if (design[0] == w && design[1] == h) return result;
    if (design[0] != width || design[1] != height) return 0;
    design[0] = w;
    design[1] = h;
    return result;
}
#pragma clang section text=".text147" rodata=".rodata147"
