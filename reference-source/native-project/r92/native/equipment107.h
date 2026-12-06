#ifndef CROWNLESS_EQUIPMENT107_H
#define CROWNLESS_EQUIPMENT107_H
#include <stddef.h>
#include <stdint.h>

#define GEAR_LIMIT107 512
#define GEAR_SKILLS107 8
enum GearGoal107 { GEAR_ATTACK107, GEAR_DEFENSE107, GEAR_RECOVERY107, GEAR_SKILL107, GEAR_GOALS107 };
typedef struct {
    uint32_t id;
    int32_t attack,defense,recovery,hp;
    uint16_t only,effect_count;
    uint32_t name_offset,effect_start;
} GearRow107;
typedef struct {
    const GearRow107 *rows;
    const uint32_t *effects;
    const char *names;
    uint32_t count;
} GearCatalog107;
typedef struct {
    uint32_t general,slots,items[3],locks[3],skills[GEAR_SKILLS107],skill_count;
    uint32_t loose[GEAR_LIMIT107],worn[GEAR_LIMIT107];
    uint32_t extra_item;
    /* Runtime only; no legacy catalog or native preset ABI change. */
    uint32_t uid[4],serial[4],level[4],instance_hash,instance_revision;
} GearView107;
typedef struct {
    uint32_t slot,before,after;
    int32_t from_value,to_value;
    uint32_t before_uid,after_uid,after_serial,before_level,after_level;
    int32_t before_metrics[4],after_metrics[4];
} GearProposal107;
int gear_catalog107(GearCatalog107 *catalog,const void *bytes,size_t length);
int gear_index107(const GearCatalog107 *catalog,uint32_t id);
int gear_choose107(const GearCatalog107 *catalog,const GearView107 *view,
                   enum GearGoal107 goal,GearProposal107 *out);
int gear_same107(const GearCatalog107 *catalog,const GearView107 *a,const GearView107 *b);
#endif
