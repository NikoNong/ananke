#ifndef CROWNLESS_VICTORIES2928_H
#define CROWNLESS_VICTORIES2928_H
#define VICTORY_ENTRY2928 __attribute__((used,noinline))
#define VICTORY_ANCHORS2928 24u
#define VICTORY_CLAIMS2936 8u
#define VICTORY_CORES2936 12u
typedef unsigned long VPtr2928;
typedef struct {
 unsigned target,tier,minCities,minCaptures,needOpponents,coreCount,heldCores;
 unsigned completedClaim,ready,hold,complete,score;
 const char *title[2];
 unsigned tiles[VICTORY_CORES2936],heldMask;
 const char *cities[VICTORY_CORES2936][2];
} VictoryClaim2936;
typedef struct {
 unsigned era,actorIndex,countryId,routeIndex,anchorCount,needCities,minCities;
 unsigned heldAnchors,ownedCities,availableMask,heldMask,complete,oldMap,minTurn,currentTurn;
 const char *title[2];
 unsigned tiles[VICTORY_ANCHORS2928];
 const char *cities[VICTORY_ANCHORS2928][2];
 unsigned stageMask,strategicMask,requiredMask,stageCities,stageAnchors,stageHeld,stageComplete;
 unsigned initialCities,minCaptures,capturedForeign,needOpponents,defeatedOpponents,totalOpponents;
 unsigned needHold,hold,militaryReady,progressScore,strategicScore,qualifiedKind,claimCount,unsupportedIdentity;
 VictoryClaim2936 claims[VICTORY_CLAIMS2936];
} VictoryProgress2928;
/* actorIndex is the zero-based BTL roster entry. Pass -1 only for a unique
 * country template. The title/name pointers remain valid for the process. */
VICTORY_ENTRY2928 int victory_lookup2928(unsigned era,int actorIndex,unsigned countryId,VictoryProgress2928 *out);
VICTORY_ENTRY2928 int victory_progress2928(VPtr2928 world,VPtr2928 base,VictoryProgress2928 *out);
/* Formats the same route for both callers. preview omits live counts. Each
 * page contains a bounded number of city rows; zero-based page is clamped. */
VICTORY_ENTRY2928 unsigned victory_format2928(const VictoryProgress2928 *view,unsigned english,unsigned preview,
                           unsigned page,unsigned rows,char *out,unsigned capacity);
/* 0 unavailable, 1 first offer, 2 banked for later, 3 settlement confirmed,
 * 4 finished. Only the two explicit UI actions may checkpoint a choice. */
VICTORY_ENTRY2928 int victory_choice_state2928(VPtr2928 world,VPtr2928 base);
VICTORY_ENTRY2928 int victory_choice_action2928(VPtr2928 scene,VPtr2928 base,unsigned action);
VICTORY_ENTRY2928 int victory_ordinary2928(VPtr2928 world,unsigned condition,unsigned char *result,VPtr2928 base);
/* Exact World::CalculateScore callsite adapter; the original Stage/HQ
 * first-win transaction, prize tier lookup and experience path remain intact. */
VICTORY_ENTRY2928 unsigned victory_score2936(VPtr2928 country);
VICTORY_ENTRY2928 void victory_settlement2936(VPtr2928 stage,unsigned era,unsigned country,unsigned score,VPtr2928 result);
#endif
