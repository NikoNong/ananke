#ifndef CITY_SPRITE2932_H
#define CITY_SPRITE2932_H
/* Exact aliases from the original buildings_hd.xml, independently cropped.
 * Generic building_ID.png is absent. Ambiguous building_22_5 is omitted,
 * therefore it and genuinely missing styles use native final style-1 fallback. */
static unsigned ad_city_style2932(unsigned id,unsigned style){
 static const unsigned available[6]={0x17ffeu,0x17ffeu,0x17ffeu,0x17fd6u,0x17ff6u,0x17ff6u};
 if(id<19||id>24)return 0;
 return style<32&&(available[id-19]&(1u<<style))?style:1u;
}
#endif
