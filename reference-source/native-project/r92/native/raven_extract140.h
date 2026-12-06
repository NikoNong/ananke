#ifndef CROWNLESS_RAVEN_EXTRACT140_H
#define CROWNLESS_RAVEN_EXTRACT140_H
#include "receipts92.h"
void raven_extract_begin140(R92P country,R92P base);
void raven_extract_end140(R92P country,R92P base);
void raven_extract_owner140(R92P area,R92P next,R92P base);
void raven_extract_move140(R92P army,R92P next,R92P base);
void raven_extract_army_owner140(R92P army,R92P next,R92P base);
void raven_extract_health140(R92P army,int next,R92P base);
void raven_extract_prepare140(R92P manager,R92P base);
int raven_extract_outcome140(R92P world,unsigned char *result,R92P base);
int raven_extract_condition140(R92P world,R92U condition,R92P base);
int raven_extract_open140(R92P scene,R92P kernel,R92P base);
int raven_extract_back140(R92P scene,R92P kernel,R92P base);
int raven_extract_idle140(R92P base);
#endif
