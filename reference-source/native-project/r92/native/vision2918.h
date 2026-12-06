#ifndef CROWNLESS_VISION2918_H
#define CROWNLESS_VISION2918_H
#include "receipts92.h"
#define VISION2918_DOMAIN 92045u
#define VISION2922_CACHE_OFFSET 0x2b00u
#define VISION2922_CACHE_END 0x5800u
/* Same observer rule for human and AI. Terrain and settlement positions stay
 * public. This predicate controls current unit intelligence, not map validity.
 * A bounded cache is invalidated by world receipt revisions and AI decisions. */
int vision2918_visible(unsigned long observerCountry,unsigned long area,unsigned long base);
void vision2918_invalidate(unsigned long base);
/* Read-only AI planning boundaries invalidate that observer, preserving the
 * player's independent render cache. Real world/receipt changes still expire both. */
void vision2918_invalidate_observer(unsigned long observerCountry,unsigned long base);
void vision2922_counters(unsigned long base,unsigned *threeCounters);
int vision2918_active(unsigned long base);
/* Lives on the synchronous renderer's stack. Never retained by the map or AI. */
typedef struct {
 unsigned long map, observer, base;
 const ReceiptBank92 *exploration;
 unsigned tiles, block, lower, upper;
} VisionFrame2925;
int vision_frame_begin2925(VisionFrame2925 *frame, unsigned long map, unsigned long base);
int vision_frame_visible2925(const VisionFrame2925 *frame, unsigned long area);
int vision_frame_explored2925(VisionFrame2925 *frame, unsigned long area);
void vision2918_observe_country(unsigned long country,unsigned long base);
void vision2918_observe_move(unsigned long army,unsigned long nextArea,unsigned long base);
int vision2918_explored(unsigned long area,unsigned long base);
int vision2918_valid_bank(const ReceiptBank92 *bank);
#endif
