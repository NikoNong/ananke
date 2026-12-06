#ifndef CROWNLESS_DIFFICULTY2918_INTERNAL_H
#define CROWNLESS_DIFFICULTY2918_INTERNAL_H
#include "difficulty2918.h"
#include "receipts92.h"
#include "undo178.h"
/* Dedicated 256-byte window; address is centrally reserved in native_layout72.h. */
#define DIFFICULTY2918_MAGIC 0x44323918u
typedef struct {
 R92U magic,settingLoaded,settingMode,settingSequence;
 R92U worldMode,worldIdent,worldReady,worldChoice,worldHasRecord;
 R92P world;
} DifficultyState2918;
_Static_assert(sizeof(DifficultyState2918)<=256,"difficulty state reservation");
_Static_assert(JL_DIFFICULTY2918>=JL_UNDO178+0x8000ul && JL_DIFFICULTY2918+0x1000ul<=JL_AI2918 && JL_AI2918<=JL_END72,"difficulty RW window overlap");
DifficultyState2918 *difficulty2918_state(R92P base);
int difficulty2918_valid_bank(const ReceiptBank92 *bank);
/* Only successful freshly read compact scenarios may create a new record.
 * Explicit NORMAL=0 is recorded too; absence always remains a legacy save. */
int difficulty2918_stage(Receipts92 *store,R92U token,R92U worldMode,R92U worldIdent,R92U choice);
R92U difficulty2918_bank_mode(const ReceiptBank92 *bank,R92U worldMode,R92U worldIdent);
int difficulty2918_supported(R92U worldMode);
R92U difficulty2918_load_begin(R92P world,R92U compactMode,R92P base);
int difficulty2918_load_finish(R92P world,R92U compactMode,int success,R92U choice,R92P base);
void difficulty2918_clear_world(R92P base);
#endif
