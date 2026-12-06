#ifndef CROWNLESS_EMBER_REWARD_H
#define CROWNLESS_EMBER_REWARD_H

/* Only the four equipment milestones use this transaction. The profile snapshot
   includes the achievement, reward items, currencies, bag and worn equipment. */
typedef struct {
    unsigned achievement, stage, gear;
} EmberReward;

enum EmberResult {
    EMBER_UNAVAILABLE = 0,
    EMBER_SAVED = 1,
    EMBER_ALREADY_CLAIMED = 2,
    EMBER_PRE_SAVE_FAILED = 3,
    EMBER_RETRY_SAVE = 4
};
enum EmberProgress {
    EMBER_NOT_READY = 0,
    EMBER_READY = 1,
    EMBER_CLAIMED = -1
};
typedef struct {
    /* Check star eligibility, visibility, and the canonical achievement id. */
    int (*progress)(void *, const EmberReward *);
    /* Return 1 for present in bag, worn, or a saved legacy stage payout;
       0 for a normally unowned reward and -1 for an incomplete profile. */
    int (*accounted)(void *, const EmberReward *);
    int (*checkpoint)(void *);
    /* Return the normal UnlockId. Persisted progress distinguishes it from
       a failed (or legitimately final) grant returning zero. */
    int (*grant)(void *, const EmberReward *, int include_equipment);
} EmberRewardOps;

const EmberReward *ember_reward_find(unsigned id);
int ember_reward_claim(const EmberRewardOps *ops, void *ctx, unsigned id, int *next_id);
/* Normalize only the single equipment instance changed by this claim. */
typedef struct {
    int (*quantity)(void *, unsigned);
    void (*add_one)(void *, unsigned);
    void (*take_one)(void *, unsigned);
} EmberBagOps;
int ember_reward_reconcile(const EmberBagOps *ops, void *bag, unsigned gear,
                           int initial, int include_equipment);
#endif
