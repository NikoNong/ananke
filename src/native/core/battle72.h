#ifndef JUNLUE_BATTLE72_H
#define JUNLUE_BATTLE72_H
#include "native_layout72.h"
typedef unsigned long B72P;
typedef unsigned int B72U;
#define B72_OFFSET (JL_CAMPAIGN72+0x3000ul)
#define B72_VERSION 7201u
#define B72_FACTORS 8u
#define B72_CELLS 768u
typedef struct { B72P key; int value; B72U reserved; } BattleCell72;
typedef struct {
 B72U count,next_uid,revision,reserved;
 BattleCell72 cells[B72_CELLS];
} BattleLedger72;
/* This transient call frame contains no persistent unit pointers. */
typedef struct {
 B72U magic,version,depth,prepared,sealed,count,error,serial;
 B72P greenbox;
 int damage,flat,result,factors[B72_FACTORS];
 B72P source,target;
 int prior[2],final[2];
 B72U seen[2];
 BattleLedger72 ledger;
 B72U packetPhase,receiptToken,counterAccepted104,counterIncoming105;
} Battle72;
_Static_assert(sizeof(Battle72)<=0x4000,"battle callback frame overlaps roster");
int battle_packet72(int damage,int flat,const int *percent,B72U count);
int battle_control72(B72P argument,B72U operation,B72U value,B72P base);
int battle_damage72(int damage,B72P sourceArea,B72P targetArea,B72U phase,B72P base);
void battle_begin72(B72P fight,B72P base);
int battle_idle72(B72P base);
long battle_readonly105(const char *name,const B72P *args,int count,int *ok,B72P base);
long battle_lua92(const char *name,const B72P *args,int count,int *ok,B72P base);
void battle_clear72(B72P base);
B72P battle_wrap_save72(B72P raw,B72U *size,B72U mode,B72P base);
int battle_peel72(const unsigned char *raw,B72U size,B72U *old,BattleLedger72 *out);
void battle_restore72(B72P base,const BattleLedger72 *ledger);
#endif
