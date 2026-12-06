/* Read-only provenance for the narrowly scoped legacy-country repair.
 * The stock loader does not restore World+0x219 before CCountry::Load. Its
 * validated file header, rather than that temporary zero flag, determines
 * whether this particular disk save was still in progress.
 */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
typedef unsigned long A;
typedef unsigned U;
typedef struct { A active_world, completed_world; U pending_kind, flags; } Scope2928;
_Static_assert(sizeof(Scope2928)==24,"Private load context has a fixed size");
_Static_assert(sizeof(Ui50)<=0x19000,"UI state must end before campaign state");
__attribute__((used)) const U frontier_player_state_offset2928=
 UI50_OFFSET+__builtin_offsetof(Ui50,frontier_restore2928);
static A clean(A p){return p&0x00ffffffffffffffUL;}
static Scope2928*state(A b){return (void*)(b+UI50_OFFSET+__builtin_offsetof(Ui50,frontier_restore2928));}

/* Called only after the unchanged original 0x1f4a13c header validator. */
__attribute__((used)) void frontier_player_header2928(A data,U size,int accepted){
 Scope2928*s=state(ui_base50());s->pending_kind=0;
 if(!(accepted&1)||!data||size<0x54)return;
 const unsigned char*h=(const void*)clean(data);
 U mode=(U)h[12]|(U)h[13]<<8|(U)h[14]<<16|(U)h[15]<<24;
 if(mode==2)s->pending_kind=h[0x4d]?2u:1u;
}

/* Nestable, game-thread-only scope; the original body reader runs once with
 * every argument unchanged. Neither end flags nor the input bytes are edited.
 * Bit 0 permits migration only inside a known unfinished conquest read;
 * bit 1 remembers an actually loaded finished file for read-only consumers.
 */
__attribute__((used)) int frontier_player_load2928(A world,A raw,U len,U mode,U flags){
 A b=ui_base50();Scope2928*s=state(b);
 A previous_world=s->active_world;U previous_allow=s->flags&1u,kind=s->pending_kind;
 s->pending_kind=0;s->active_world=clean(world);
 s->flags=(s->flags&~1u)|(kind==1u);
 int result=((int(*)(A,A,U,U,U))(b+0x1f4a000))(world,raw,len,mode,flags);
 s->active_world=previous_world;s->flags=(s->flags&~1u)|previous_allow;
 if(result){s->completed_world=clean(world);s->flags=(s->flags&~2u)|(kind==2u?2u:0u);}
 return result;
}

/* Lifetime: successful load until another load succeeds or a real new-game
 * player is initialized. The fresh-player assembly clears this private state.
 * No game result, reward, relationship or save data is changed by this getter.
 */
__attribute__((used)) int frontier_player_loaded_finished2928(A world,A b){
 Scope2928*s=state(b);world=clean(world);
 return world&&s->completed_world==world&&(s->flags&2u)&&*(U*)(world+0x1f4)==2;
}

#include "frontier_build_place95.inc"

#include "country_lookup2937.inc"
