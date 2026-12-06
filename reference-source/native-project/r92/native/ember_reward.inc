static const EmberReward ember_rewards[] = {
    {86000, 27401, 26012},
    {86001, 27402, 26014},
    {86002, 27403, 26011},
    {86004, 27411, 26013},
};

const EmberReward *ember_reward_find(unsigned id) {
    /* The fixed-page module relocates as a whole. Keep this lookup in the
       integer domain so optimizing clang cannot emit an absolute pointer
       jump table for these five nearby achievement IDs. */
    static const unsigned char row_by_id[] = {0, 1, 2, 255, 3};
    if (id < 86000 || id > 86004) return 0;
    const volatile unsigned char *indices = row_by_id;
    unsigned at = indices[id-86000];
    if (at < sizeof ember_rewards / sizeof *ember_rewards) return ember_rewards + at;
    return 0;
}

int ember_reward_reconcile(const EmberBagOps *ops, void *bag, unsigned gear,
                           int initial, int include_equipment) {
    if (initial < 0 || initial >= 0x7ffffffe) return 0;
    int now = ops->quantity(bag, gear);
    int wanted = initial + (include_equipment != 0);
    if (now == wanted) return 1;
    /* A checked stock payout can skip an ordinary unique item or still give
       one to a legacy owner. Do not touch unrelated stack changes. */
    if (include_equipment && now == initial) ops->add_one(bag, gear);
    else if (!include_equipment && now == initial + 1) ops->take_one(bag, gear);
    else return 0;
    return ops->quantity(bag, gear) == wanted;
}

int ember_reward_claim(const EmberRewardOps *ops, void *ctx, unsigned id, int *next_id) {
    *next_id = 0;
    const EmberReward *reward = ember_reward_find(id);
    if (!reward) return EMBER_UNAVAILABLE;
    int progress = ops->progress(ctx, reward);
    if (progress == EMBER_CLAIMED) {
        /* This also retries a failed post-grant write. Never invoke the
           payment on a claimed row, including after loading a different HQ. */
        return ops->checkpoint(ctx) ? EMBER_ALREADY_CLAIMED : EMBER_RETRY_SAVE;
    }
    if (progress != EMBER_READY) return EMBER_UNAVAILABLE;
    int accounted = ops->accounted(ctx, reward);
    if (accounted < 0) return EMBER_UNAVAILABLE;
    if (!ops->checkpoint(ctx)) return EMBER_PRE_SAVE_FAILED;
    int next = ops->grant(ctx, reward, accounted == 0);
    if (ops->progress(ctx, reward) != EMBER_CLAIMED) return EMBER_UNAVAILABLE;
    if (!ops->checkpoint(ctx)) return EMBER_RETRY_SAVE;
    *next_id = next;
    return EMBER_SAVED;
}
