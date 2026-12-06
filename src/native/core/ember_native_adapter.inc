/* These adapters reuse the Crownless project's inventory, stage receipt and
   two-file HQ operations. The stock achievement manager issues all resources,
   unlocks, notifications and timestamps through its regular claim path. */
extern int equipment_checkpoint107(R92P kernel, R92P base);

typedef struct {
    unsigned busy, pending, reconcile, gear;
    int initial, include_equipment;
    R92P kernel, manager, row, inventory;
    unsigned achievement;
} EmberState;

typedef struct {
    R92P base, kernel, manager, row, inventory;
    int initial;
    EmberState *state;
} EmberContext;

_Static_assert(sizeof(EmberState) < 128, "reward guard allocation");
_Static_assert(JL_REWARDS142 + 128 <= JL_TEXTURE149, "overlapping reward guard");

static int ember_quantity(void *opaque, unsigned id) {
    EmberContext *c = opaque;
    return ((int (*)(R92P, unsigned))(c->base + 0x228104))(c->inventory, id);
}
static void ember_add(void *opaque, unsigned id) {
    EmberContext *c = opaque;
    ((void (*)(R92P, unsigned, unsigned))(c->base + 0x227b2c))(c->inventory, id, 0);
}
static void ember_take(void *opaque, unsigned id) {
    EmberContext *c = opaque;
    ((void (*)(R92P, unsigned, unsigned))(c->base + 0x228808))(c->inventory, id, 0);
}
/* Load callback addresses PC-relatively at runtime. The game module is
   relocatable and does not publish a writable table of absolute pointers. */
static void ember_bag_ops(volatile EmberBagOps *ops) {
    ops->quantity = ember_quantity;
    ops->add_one = ember_add;
    ops->take_one = ember_take;
}
static R92P ember_inventory(R92P kernel, R92P base) {
    R92P store = ((R92P (*)(R92P))(base + 0x1e03c8))(kernel);
    return pointer142(store, 0x18);
}

static int ember_progress(void *opaque, const EmberReward *reward) {
    EmberContext *c = opaque;
    R92P row = c->row, cfg = pointer142(row, 0);
    int kind = reward->achievement == 86004 ? 33 : 32;
    if (!row || !cfg || value142(row, 8) != (int)reward->achievement ||
        value142(cfg, 0) != (int)reward->achievement ||
        value142(cfg, 0xc) != kind || value142(cfg, 0x14) != kind)
        return EMBER_NOT_READY;
    int status = value142(row, 0xc);
    if (status == -1) return EMBER_CLAIMED;
    return status == 1 && *(const unsigned char *)(row+0x1c) ? EMBER_READY : EMBER_NOT_READY;
}

static int ember_accounted(void *opaque, const EmberReward *reward) {
    EmberContext *c = opaque;
    if (!c->inventory) return -1;
    int n = ember_quantity(c, reward->gear);
    if (n < 0 || n >= 0x7ffffffe) return -1;
    c->initial = n;
    if (n) return 1;
    R92P receipt = ((R92P (*)(unsigned, unsigned))(c->base + 0x1b4c000))
        (reward->stage | 0x78000000u, 0);
    receipt &= 0x00fffffffffffffful;
    if (receipt && value142(receipt, 4) == 1 && value142(receipt, 8) == (int)reward->gear)
        return 1;
    R92P game = pointer142(c->kernel, 0x2f8), hq = pointer142(game, 0x70);
    R92P roster = pointer142(hq, 0x80);
    if (!roster) return -1;
    R92P first = pointer142(roster, 0x10), end = pointer142(roster, 0x18), cap = pointer142(roster, 0x20);
    if (((first|end|cap) & 7) || end < first || cap < end || (!first && (end||cap)) || end-first > 8192*8)
        return -1;
    for (R92P at=first; at<end; at+=8) {
        R92P officer = pointer142(at, 0);
        for (unsigned i=0; officer && i<4; ++i) {
            R92P item = ((R92P(*)(R92P,unsigned))(c->base+0x206ef0))(officer,i);
            if (item && (unsigned)value142(item, 0) == reward->gear) return 1;
        }
    }
    return 0;
}

/* Clear an obsolete RAM retry when this HQ or achievement record has been
   replaced. Never apply the previous profile's quantity to the new one. */
static int ember_flush(EmberContext *c) {
    EmberState *p = c->state;
    if (!p->pending) return 1;
    if (c->kernel == p->kernel && c->manager == p->manager && !c->inventory) return 0;
    if (c->kernel != p->kernel || c->manager != p->manager ||
        p->row != reward142(c->manager, p->achievement) || value142(p->row, 0xc) != -1 ||
        c->inventory != p->inventory) {
        p->pending = p->reconcile = 0;
        return 1;
    }
    if (p->reconcile) {
        EmberBagOps bag;
        ember_bag_ops(&bag);
        if (!ember_reward_reconcile(&bag, c, p->gear, p->initial, p->include_equipment))
            return 0;
        /* Subsequent saves may legitimately sell or equip this item. Once
           reconciled, a failed HQ write must never change its quantity. */
        p->reconcile = 0;
    }
    if (!equipment_checkpoint107(c->kernel, c->base)) return 0;
    p->pending = 0;
    return 1;
}

static int ember_checkpoint(void *opaque) {
    EmberContext *c = opaque;
    if (c->state->pending) return ember_flush(c);
    return equipment_checkpoint107(c->kernel, c->base);
}

static int ember_grant(void *opaque, const EmberReward *reward, int include_equipment) {
    EmberContext *c = opaque;
    int result = ((int (*)(R92P, int))(c->base+0x16e9884))(c->manager, (int)reward->achievement);
    if (ember_progress(c, reward) != EMBER_CLAIMED) return result;
    EmberState *p = c->state;
    p->kernel = c->kernel; p->manager = c->manager; p->inventory = c->inventory; p->row = c->row;
    p->achievement = reward->achievement; p->gear = reward->gear; p->initial = c->initial;
    p->include_equipment = include_equipment; p->pending = 1; p->reconcile = 1;
    return result;
}
static void ember_claim_ops(volatile EmberRewardOps *ops) {
    ops->progress = ember_progress;
    ops->accounted = ember_accounted;
    ops->checkpoint = ember_checkpoint;
    ops->grant = ember_grant;
}

/* The chapter screen calls this on its ordinary refresh. Disk retries require
   a live, matching HQ and never replay the stock achievement transaction. */
void ember_reward_retry142(R92P kernel, R92P base) {
    EmberState *s = (void *)(base + JL_REWARDS142);
    if (!s->pending || s->busy || !kernel) return;
    R92P iface = ((R92P (*)(R92P, const char *))(base+0x1dd674))(kernel, "Achievement");
    iface &= 0x00fffffffffffffful;
    if (!iface) return;
    EmberContext ctx = {.base=base,.kernel=kernel,.manager=iface-8,.inventory=ember_inventory(kernel,base),.state=s};
    s->busy = 1;
    ember_flush(&ctx);
    s->busy = 0;
}
