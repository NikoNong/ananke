/* General::GetSpentMedals traverses the configured initial skill slots.
 * A vacant slot is valid (-1 in General.json -> null in the parsed vector).
 * Learned and Crownless skills may have no configured initial type; skip
 * vacant slots and let the original loop use initial level zero.
 * Preserve every register and the original comparison/upgrade accounting.
 */
.text
.global skill_initial_value144
skill_initial_value144:
 cbz x11, 1f
 ldr w12, [x11,#0x20]
 b skill_initial_compare144
1:
 b skill_initial_next144

/* A data lookup may return a chapter hidden in the current catalog. Its
 * difficulty remains ordinary/IF for reward resolution, independent of UI. */
.global campaign_reward_difficulty144
campaign_reward_difficulty144:
 ldr w8,[x19,#4]
 and w8,w8,#~0x10000
 b campaign_reward_compare144
