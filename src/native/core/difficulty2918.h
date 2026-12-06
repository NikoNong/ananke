#ifndef CROWNLESS_DIFFICULTY2918_H
#define CROWNLESS_DIFFICULTY2918_H
/* Frozen public contract, 2026-11-26. Settings affect future new battles only.
 * Ordinary/restored unmarked saves keep original AI; legacy challenge is a
 * distinct value and never acquires a new difficulty profile or resources. */
typedef unsigned int DifficultyMode2918;
typedef unsigned long DifficultyBase2918;
enum {
 DIFFICULTY2918_NORMAL=0,
 DIFFICULTY2918_HARD=1,
 DIFFICULTY2918_PURGATORY=2,
 DIFFICULTY2918_REALISTIC=3,
 DIFFICULTY2918_LEGACY_CHALLENGE=4
};
#define DIFFICULTY2918_NO_WORLD 0xffffffffu
#define DIFFICULTY2918_DOMAIN 92041u
#define DIFFICULTY2918_SCHEMA 1u
#define DIFFICULTY2918_STRENGTH_DOMAIN 92043u
#define DIFFICULTY2918_STRENGTH_SCHEMA 1u
#define DIFFICULTY2918_STRENGTH_VERSION 1u
/* Invalid/missing preference defaults to NORMAL. A failed durable write
 * returns 0 and retains the previously committed preference. */
DifficultyMode2918 difficulty2918_setting(DifficultyBase2918 base);
int difficulty2918_set_setting(DifficultyBase2918 base,DifficultyMode2918 mode);
/* Returns immutable current-world mode, LEGACY_CHALLENGE or NO_WORLD.
 * Never consults the preference to reinterpret an existing world. */
DifficultyMode2918 difficulty2918_current(DifficultyBase2918 base);
/* Returns 0..3. No world, ordinary old saves, unsupported modes and legacy
 * challenge return 0. A result is an AI ruleset, not a resource grant. */
DifficultyMode2918 difficulty2918_ai_profile(DifficultyBase2918 base);
/* Immutable new-world strength rules. 0 means no opt-in record, including
 * every older save; 1 is the first published ruleset. The strength module
 * applies the selected legal enemy roster while battle rules stay symmetric.
 * Ordinary, unsupported, network and absent worlds always return 0. */
unsigned int difficulty2918_strength_ruleset(DifficultyBase2918 base);
#endif
