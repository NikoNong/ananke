#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
#include "city_recruitment2930.h"

static int city_recruit_class2930(int building_id) {
    if (building_id >= 19 && building_id <= 24) return 1;
    switch (building_id) {
        case 11: return 2;
        case 12: return 3;
        case 13: return 4;
        case 38: return 7;
        default: return 0;
    }
}

static unsigned city_recruit_site2930(const CityRecruitCity2930 *city, int army_type,
                                      const CityRecruitCell2930 *cell) {
    if (city->country_index < 0 || city->city_tile < 0 || city->city_owner != city->country_index)
        return CR2930_WRONG_OWNER;
    if (!cell) return CR2930_MISSING_BUILDING;
    if (cell->tile < 0 || cell->district_city != city->city_tile ||
        ((army_type == 1) != (cell->tile == city->city_tile))) return CR2930_WRONG_CITY;
    if (cell->facility_owner != city->country_index) return CR2930_WRONG_OWNER;
    if (!army_type || city_recruit_class2930(cell->building_id) != army_type)
        return CR2930_MISSING_BUILDING;
    return CR2930_READY;
}

unsigned city_recruit_sources2930(const CityRecruitCity2930 *city, int army_type,
                                  const CityRecruitCell2930 *map, unsigned count,
                                  CityRecruitVisit2930 visit, void *context) {
    unsigned matches = 0;
    if (!city || !map) return 0;
    for (unsigned i = 0; i < count; ++i) {
        if (city_recruit_site2930(city, army_type, &map[i]) != CR2930_READY) continue;
        ++matches;
        if (visit) visit(context, &map[i]);
    }
    return matches;
}

unsigned city_recruit_status2930(const CityRecruitCity2930 *city,
                                 const CityRecruitUnit2930 *unit, const CityRecruitCell2930 *cell) {
    if (!city || !unit || unit->army_id <= 0 || !unit->in_country_roster || !unit->in_era ||
        unit->gold < 0 || unit->industry < 0 || unit->population < 0 || unit->min_city_level < 0)
        return CR2930_UNAVAILABLE;
    unsigned status = city_recruit_site2930(city, unit->army_type, cell);
    if (status) return status;
    if (cell->occupied) status |= CR2930_OCCUPIED;
    if (city->city_level < unit->min_city_level) status |= CR2930_CITY_LEVEL;
    if (!unit->tech_unlocked) status |= CR2930_TECH;
    if (city->gold < unit->gold) status |= CR2930_GOLD;
    if (city->industry < unit->industry) status |= CR2930_INDUSTRY;
    if (city->population_free < unit->population) status |= CR2930_POPULATION;
    return status;
}

unsigned city_recruit_troops2930(const CityRecruitCell2930 *map, unsigned count, int country) {
    unsigned result = 0;
    if (!map || country < 0) return 0;
    /* The engine supplies each map cell once. Moving onto foreign ground does
     * not transfer a unit; fortifications can occupy a cell without being troops. */
    for (unsigned i = 0; i < count; ++i)
        if (map[i].occupied && map[i].unit_is_troop && map[i].unit_owner == country) ++result;
    return result;
}

unsigned city_recruit_confirm2930(int city_tile, int army_id, int spawn_tile,
                                  CityRecruitResolve2930 resolve, void *context, unsigned long base) {
    CityRecruitCity2930 city;
    CityRecruitUnit2930 unit;
    CityRecruitCell2930 cell;
    unsigned long country = 0;
    if (!resolve || city_tile < 0 || spawn_tile < 0 || army_id <= 0 ||
        !resolve(context, city_tile, army_id, spawn_tile, &city, &unit, &cell, &country) || !country ||
        city.city_tile != city_tile || unit.army_id != army_id || cell.tile != spawn_tile)
        return CR2930_UNAVAILABLE;
    unsigned status = city_recruit_status2930(&city, &unit, &cell);
    if (status) return status;
    /* Normal mode on the facility tile. The established factory owns quoting,
     * discounts, resource deduction, population, spawning, and failure handling. */
    return faction_quote_buy2913(country, (unsigned)army_id, (unsigned)spawn_tile, 0, base) == 1
        ? CR2930_READY : CR2930_REFUSED;
}

static __attribute__((noinline)) int city_recruit_live_occupied2930(unsigned long area, unsigned long base) {
    int available = 0;
    long unit = battle_lua92("Lua_CUnitAreaGetArmyptr", &area, 1, &available, base);
    /* During world setup the Lua interface can be absent. The original factory
     * still performs its own authoritative availability check in that case. */
    return available && unit != 0;
}
#pragma clang section text=".text2913" rodata=".rodata2913"
