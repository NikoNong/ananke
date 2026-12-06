#ifndef CROWNLESS_CITY_RECRUITMENT2930_H
#define CROWNLESS_CITY_RECRUITMENT2930_H

/* Row IDs are BuildingSettings.Id. Tile, parent city and country index may
 * each legitimately be zero. An unassigned parent/owner uses -1. */
typedef struct {
    int tile, district_city, building_id, facility_owner;
    int occupied, unit_is_troop, unit_owner;
} CityRecruitCell2930;

typedef struct {
    int city_tile, country_index, city_owner, city_level;
    int gold, industry, population_free;
} CityRecruitCity2930;

typedef struct {
    int army_id, army_type, min_city_level;
    /* Use the game's current country/era roster, country-specific technology
     * and actual discounted quote. A country's acquired identity can change. */
    int in_country_roster, in_era, tech_unlocked;
    int gold, industry, population;
} CityRecruitUnit2930;

enum CityRecruitStatus2930 {
    CR2930_READY = 0, CR2930_UNAVAILABLE = 1, CR2930_MISSING_BUILDING = 2,
    CR2930_WRONG_CITY = 4, CR2930_WRONG_OWNER = 8, CR2930_OCCUPIED = 16,
    CR2930_CITY_LEVEL = 32, CR2930_TECH = 64, CR2930_GOLD = 128,
    CR2930_INDUSTRY = 256, CR2930_POPULATION = 512, CR2930_REFUSED = 1024
};

/* Source visitor returns individual facilities, including occupied ones. A
 * group with zero facilities stays locked when its national roster has rows. */
typedef void (*CityRecruitVisit2930)(void *context, const CityRecruitCell2930 *cell);
unsigned city_recruit_sources2930(const CityRecruitCity2930 *city, int army_type,
                                 const CityRecruitCell2930 *map, unsigned cell_count,
                                 CityRecruitVisit2930 visit, void *context);
unsigned city_recruit_status2930(const CityRecruitCity2930 *city,
                                const CityRecruitUnit2930 *unit, const CityRecruitCell2930 *cell);
unsigned city_recruit_troops2930(const CityRecruitCell2930 *map, unsigned cell_count, int country);

/* Queries run on the game's main thread. The city view supplies a fresh
 * snapshot and country handle from its active world at confirm time. */
typedef int (*CityRecruitResolve2930)(void *context, int city_tile, int army_id, int spawn_tile,
                                     CityRecruitCity2930 *city, CityRecruitUnit2930 *unit,
                                     CityRecruitCell2930 *cell, unsigned long *country);
unsigned city_recruit_confirm2930(int city_tile, int army_id, int spawn_tile,
                                  CityRecruitResolve2930 resolve, void *context, unsigned long base);
#endif
