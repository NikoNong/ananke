/* Four campaign recruits follow the original general definitions in both tables. */
#ifndef RAVEN_TABLES105_H
#define RAVEN_TABLES105_H
/* These six VI variants are granted by worn equipment. The roster and its
 * position sidecar always hold the V root. Stock GetSkill computes VI. */
static inline unsigned raven_skill_root105(unsigned skill) {
    switch (skill) {
    case 871915: return 871901;
    case 871916: return 871902;
    case 871904: case 871906: case 871908: case 871910: case 871912: case 871914:
        return skill - 1;
    default:
        return skill;
    }
}
static inline unsigned long raven_original_count105(const unsigned long *rows, unsigned long count,
                                                     unsigned long first_count, unsigned long second_count) {
    if (count == first_count || count == second_count) return count;
    if (count != first_count + 4 && count != second_count + 4) return 0;
    for (unsigned i = 0; i < 4; ++i) {
        const unsigned *row = (const unsigned *)rows[count - 4 + i];
        if (!row || *row != 32760u + i) return 0;
    }
    return count - 4;
}
#endif
