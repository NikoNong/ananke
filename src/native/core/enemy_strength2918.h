#ifndef CROWNLESS_ENEMY_STRENGTH2918_H
#define CROWNLESS_ENEMY_STRENGTH2918_H
#include "receipts92.h"
#define ENEMY_STRENGTH2918_DOMAIN 92044u
#define ENEMY_STRENGTH2918_SCHEMA 1u
/* 1 applied/current, 0 ineligible/legacy, -1 unavailable/capacity. No global
 * roster, training cache, permanent inventory or difficulty preference writes. */
int enemy_strength2918_unit(R92P army,int allow_new,R92P base);
void enemy_strength2918_world(R92P world,int allow_new,R92P base);
void enemy_strength2918_country(R92P country,R92P base);
/* Read-only: 1 means a new UID cannot be admitted; existing targets restore. */
int enemy_strength2918_capacity(R92P base);
int enemy_strength2918_valid_bank(const ReceiptBank92 *bank);
#endif
