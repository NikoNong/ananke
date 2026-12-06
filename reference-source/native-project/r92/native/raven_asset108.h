#ifndef CROWNLESS_RAVEN_ASSET108_H
#define CROWNLESS_RAVEN_ASSET108_H
#include <stddef.h>
#include <stdint.h>
/* A project-owned Android asset. Caller releases it with the game's delete[]. */
char *raven_asset108(uintptr_t base, const char *name, size_t limit, size_t *size);
int raven_asset_present109(uintptr_t base, const char *name);
#endif
