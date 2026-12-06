#ifndef CROWNLESS_RAVEN_ROUTES139_H
#define CROWNLESS_RAVEN_ROUTES139_H
#include "receipts92.h"
void raven_routes_begin139(R92P country,R92P base);
void raven_routes_end139(R92P country,R92P base);
void raven_routes_owner139(R92P area,R92P next,R92P base);
void raven_routes_move139(R92P army,R92P next,R92P base);
void raven_routes_army_owner139(R92P army,R92P next,R92P base);
void raven_routes_health139(R92P army,int next,R92P base);
void raven_routes_prepare139(R92P manager,R92P base);
int raven_routes_outcome139(R92P world,unsigned char *result,R92P base);
int raven_routes_open139(R92P scene,R92P kernel,R92P base);
int raven_routes_back139(R92P scene,R92P kernel,R92P base);
#endif
