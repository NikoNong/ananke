#ifndef CROWNLESS_FACTION_OPS291305_H
#define CROWNLESS_FACTION_OPS291305_H
#include "receipts92.h"
#define F5_DOMAIN_ID 291305u
#define F5_VERSION 1u
#define F5_ARCH_NONE 0u
#define F5_ARCH_NOMAD 1u
#define F5_ARCH_CRUSADE 2u
#define F5_ARCH_MARITIME 3u
#define F5_ARCH_IMPERIAL 4u
#define F5_ARCH_FEUDAL 5u
#define F5_ARCH_IQTA 6u
#define F5_ARCH_RECONQUISTA 7u
#define F5_ARCH_RUS 8u
#define F5_ARCH_TRIBAL 9u
#define F5_ARCH_MAX 9u
#define F5_Q_ONE 1000u
int faction_ops_load_bytes(const void *data, unsigned size);
int faction_ops_ensure(R92P base);
int faction_ops_loaded(void);
void faction_ops_reset(void);
unsigned faction_ops_assign(unsigned country_id, const char *name, unsigned camp);
unsigned faction_ops_produce_q(unsigned arch, unsigned kind);
unsigned faction_ops_upkeep_q(unsigned arch);
unsigned faction_ops_recruit_q(unsigned arch);
unsigned faction_ops_exchange_q(unsigned arch);
int faction_ops_adjust_delta(unsigned arch, unsigned kind, int delta);
unsigned faction_ops_capture_eco(unsigned arch);
unsigned faction_ops_capture_mat(unsigned arch);
unsigned faction_ops_mob_every(unsigned arch);
unsigned faction_ops_mob_mat(unsigned arch);
unsigned faction_ops_mob_eco(unsigned arch);
unsigned faction_ops_levy_every(unsigned arch);
unsigned faction_ops_levy_mat(unsigned arch);
unsigned faction_ops_levy_eco(unsigned arch);
const char *faction_ops_id(unsigned arch);
const char *faction_ops_name_zh(unsigned arch);
const char *faction_ops_blurb_zh(unsigned arch);
int faction_ops_ui_copy(unsigned country_id, const char *name, unsigned camp,
                        char *id, unsigned icap, char *title, unsigned tcap,
                        char *desc, unsigned dcap);
#ifndef CROWNLESS_FACTION_OPS_HOST
void faction_ops_snapshot(R92P country, R92P base);
void faction_ops_apply_produce(R92P country, R92P base);
void faction_ops_periodic(R92P country, R92P base);
void faction_ops_on_capture(R92P neu, R92P old, R92P base);
#endif
#endif
