#ifndef CROWNLESS_CITY_RECRUIT_MAP2930_H
#define CROWNLESS_CITY_RECRUIT_MAP2930_H

/* These are the normal map enumeration and ArmySettings type accessors used
 * in realism2918.c::port_rule and ai_policy2922.c::forces in this project. */
typedef unsigned long CRMap2930;
static __attribute__((noinline,minsize,section(".textpresentation2928"))) unsigned cr_word2930(CRMap2930 p, unsigned offset) {
    return p ? *(const unsigned *)((p & 0x00ffffffffffffffUL) + offset) : 0;
}
static __attribute__((noinline,minsize,section(".textpresentation2928"))) CRMap2930 cr_ptr2930(CRMap2930 p, unsigned offset) {
    return p ? *(const CRMap2930 *)((p & 0x00ffffffffffffffUL) + offset) & 0x00ffffffffffffffUL : 0;
}
static unsigned cr_cells2930(CRMap2930 map) {
    unsigned n = cr_word2930(map, 0x150);
    return n <= 49152 ? n : 0;
}
static CRMap2930 cr_area2930(CRMap2930 map, unsigned tile, CRMap2930 b) {
    CRMap2930 area = ((CRMap2930 (*)(CRMap2930, int))(b+0x1b9948))(map, (int)tile) & 0x00ffffffffffffffUL;
    return area && cr_ptr2930(area, 0x1d0) == map && cr_word2930(area, 8) == tile ? area : 0;
}
static int cr_army_type2930(CRMap2930 row, CRMap2930 b) {
    return row ? ((int (*)(CRMap2930))(b+0x6f006a4))(row) : 0;
}
static int cr_troop2930(int type) {
    return (type >= 1 && type <= 4) || type == 7;
}
#endif
