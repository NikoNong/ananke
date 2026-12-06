#ifndef CROWNLESS_IDENTITY92_H
#define CROWNLESS_IDENTITY92_H
#include "receipts92.h"
#define I92_SCHEMA 9204u
#define I92_FIRST_FIELD 5350000u
#define I92_SLOTS 16384u
#define I92_REFERENCE_SCHEMA 9207u
#define I92_REFERENCE_FIELD 5350010u
typedef struct {R92U lo,hi;} GeneralReference92;
/* The run nonce prevents an HQ association from a previous world being used
 * in this world's receipt bank. Entity and origin are allocator IDs, not
 * GeneralSettings IDs, equipment IDs, country IDs or live pointers.
 * flags: bit 0 = provenance determined, bit 1 = summoned, bit 2 = copied;
 * zero is UNKNOWN, never evidence that a unit is a regular recruit. */
typedef struct {R92U schema,runLo,runHi,entity,origin,flags;} Identity92;
int identity_valid92(const Identity92 *id);
int identity_decode92(R92P proto,Identity92 *out);
int identity_encode92(R92P proto,const Identity92 *id,R92P base);
int identity_bind92(R92P general,const Identity92 *id,R92P base);
int identity_get92(R92P general,Identity92 *out,R92P base);
R92P identity_resolve92(const Identity92 *id,R92P base);
/* A recruitment reference has no battle nonce and survives world detachment.
 * It is stored separately from battle-local identity in GeneralArgs. */
int identity_reference_get92(R92P general,GeneralReference92 *out,R92P base);
int identity_reference_bind92(R92P general,const GeneralReference92 *ref,R92P base);
int identity_reference_create92(R92P general,GeneralReference92 *out,R92P base);
int identity_reference_ready92(R92P general,R92P base);
int identity_reference_prepare92(R92P general,GeneralReference92 *out,R92P base);
int identity_reference_decode92(R92P proto,GeneralReference92 *out);
int identity_reference_encode92(R92P proto,const GeneralReference92 *ref,R92P base);
int identity_random92(R92U out[2]);
void identity_hq_phase92(R92P data,R92P frame,R92U phase,R92P base);
void identity_hq_io92(R92U stage,R92P frame,R92P filename,R92U result,R92P base);
void identity_hq_end92(R92P frame,R92P base);
void identity_detach92(R92P general,R92P base);
R92U identity_status92(R92P general,R92P base);
R92U identity_errors92(R92P base);
void identity_forget92(R92P general,R92P base);
void identity_read92(R92P general,R92P proto,R92P base);
int identity_write92(R92P general,R92P proto,R92P base);
#endif
