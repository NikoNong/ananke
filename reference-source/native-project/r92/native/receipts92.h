#ifndef CROWNLESS_RECEIPTS92_H
#define CROWNLESS_RECEIPTS92_H
#include "native_layout72.h"
typedef unsigned int R92U;
typedef unsigned long R92P;
#define R92_VERSION 9201u
#define R92_CAPACITY 65536u
#define R92_SLOTS 131072u
#define R92_STAGED 64u
#define R92_MAX 2147483646u
#define R92_ORIGIN_RESTORED 1u
#define R92_ORIGIN_SCENARIO 2u
/* All key dimensions are exact integers, never hashes of entity identities.
 * Banks belong to one saved world. Per-owner turns belong in values so a
 * reusable receipt does not allocate a new record on every turn. */
typedef struct { R92U domain,entity,subject,field; } ReceiptKey92;
typedef struct { ReceiptKey92 key; R92U lo,hi; } Receipt92;
typedef struct {
 R92U count,revision,nextEntity,nextEvent;
 Receipt92 rows[R92_CAPACITY];
 R92U slots[R92_SLOTS];
} ReceiptBank92;
typedef struct {
 R92U magic,version,tokenSequence,activeToken,error,baseRevision;
 /* reserved is transient origin: 0=reset, 1=restored save, 2=validated new
  * compact scenario. It is not encoded in the persistent receipt bank. */
 R92U stagedCount,nextEntity,nextEvent,cursorMask,loading,reserved;
 ReceiptKey92 cursor;
 Receipt92 staged[R92_STAGED];
 ReceiptBank92 live,pending;
} Receipts92;
_Static_assert(sizeof(Receipt92)==24,"receipt disk schema");
_Static_assert(sizeof(Receipts92)<=0x600000,"receipt banks overlap next segment");
void receipts_reset92(Receipts92 *s);
int receipts_command92(Receipts92 *s,R92P a,R92U op,R92U value);
int receipts_can_commit92(const Receipts92 *s,R92U token);
/* Read-only, committed-bank lookup; does not change the Lua command cursor. */
const Receipt92 *receipts_lookup92(const ReceiptBank92 *bank,ReceiptKey92 key);
/* undo178：撤回回滚时删除移动期间新建的行（重建槽表）。只供撤回使用。 */
int receipts_remove92(ReceiptBank92 *bank,ReceiptKey92 key);
/* These routines operate on a candidate bank; callers publish it only after
 * the complete original world loader succeeds. Invalid input never touches
 * the live bank. */
int receipts_decode92(const unsigned char *raw,R92U size,R92U *old,ReceiptBank92 *candidate);
R92U receipts_encoded_size92(const ReceiptBank92 *bank);
int receipts_encode92(const ReceiptBank92 *bank,const unsigned char *raw,R92U size,unsigned char *out,R92U capacity);
#ifndef CROWNLESS_RECEIPTS_HOST92
int receipts_native92(R92P a,R92U op,R92U value,R92P base);
void receipts_clear92(R92P base);
R92P receipts_save92(R92P raw,R92U *size,R92U mode,R92P base);
int receipts_load_begin92(const unsigned char *raw,R92U size,R92U *old,R92P base);
void receipts_load_end92(R92P base,int success);
void undo_receipts178(Receipts92 *s);
void undo_reset178(R92P base,int touch_map);
#endif
#endif
