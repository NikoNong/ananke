#ifndef CROWNLESS_FACTION_DETAILS2913_H
#define CROWNLESS_FACTION_DETAILS2913_H

/* Read-only presentation of the rules for one playable era/country pair.
 * No economy, turn, reward, or save state is changed by this function.
 *
 * The existing language state selects Chinese (1) or English (2). Other
 * languages leave the original page in place by returning 0.
 *
 * Pass a non-null title and a positive title_cap. Passing body == 0 and
 * body_cap == 0 requests only the compact mechanic title. Otherwise body
 * must be non-null with a positive capacity. Capacities include the NUL.
 *
 * Returns 1 only when the complete requested text fits. Returns 0 for an
 * unknown/inapplicable pair, unsupported language, invalid arguments, or
 * insufficient capacity, and empties any writable output. No partial rule
 * text is returned. The function never splits a UTF-8 code point.
 */
int faction_ops_details_ui_copy(unsigned era, unsigned country,
                                char *title, unsigned title_cap,
                                char *body, unsigned body_cap);

void faction_battle_tick2922(unsigned long scene,unsigned long base);
int faction_battle_modal2922(unsigned long scene,unsigned long base);
int faction_battle_back2922(unsigned long scene,unsigned long base);
#endif
