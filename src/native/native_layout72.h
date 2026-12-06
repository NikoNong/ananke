#ifndef JUNLUE_NATIVE_LAYOUT72
#define JUNLUE_NATIVE_LAYOUT72
/* Purgatory 11.15.4: RX in verified 0x65d0000 gap; mod state above upstream 0x9800c14. */
#if defined(__ASSEMBLER__) && !defined(JL_CODE_HIGH72)
#error Compile through build_native92.py to select the checked gameplay code address
#endif
#define JL_SPEED72 0xb000000ul
#define JL_SEARCH72 0xb010000ul
#define JL_UI72 0xb050000ul
#define JL_CAMPAIGN72 0xb069000ul
#define JL_ROSTER72 0xb070000ul
#define JL_DISPLAY92 0xb480000ul
#define JL_RECEIPTS92 0xb490000ul
#define JL_TURNS92 0xba90000ul
#define JL_ENTITIES92 0xba91000ul
#define JL_ACTIONS92 0xba92000ul
#define JL_ACTIVE92 0xba93000ul
#define JL_HISTORY92 0xba94000ul
#define JL_SKILLPOS98 0xbbf0000ul /* CSP9: 8192 rows; old file format retained */
#define JL_GOLD98 0xba96000ul /* r98: gold-name label colours (GLD9) */
#define JL_PLATE_LANG110 (JL_GOLD98+0xd00ul)
#define JL_IDENTITY92 0xbaa0000ul
#define JL_RECOMMEND92 0xbba0000ul
#define JL_COUNTRY_FIT106 0xbc10000ul
#define JL_GEAR_LOCKS107 0xbc60000ul
#define JL_GEAR_VIEW107 0xbc80000ul
#define JL_MENU135 0xbc90000ul /* current main-form viewport and safe area */
#define JL_KB2912 0xbc91000ul /* 2.9.12 选国 UI 状态（12 KiB，止于 JL_ORDERS138） */
#define JL_MUSIC165 0xbc9dfc0ul /* 64 bytes, separate from atlas147's first 0x1fc0 bytes */
#define JL_ORDERS138 0xbc94000ul /* transient military-order UI/busy state */
#define JL_ROUTES139 0xbc96000ul /* transient route-panel state */
#define JL_EXTRACT140 0xbc98000ul /* transient extraction UI/removal guard */
#define JL_REWARDS142 0xbc9a000ul /* synchronous Raven achievement claim guard */
#define JL_TEXTURE149 0xbc9e000ul /* texture149 Cache149, 8 KiB，直至原 JL_END */
#define JL_FACTION_OPS 0xbca0000ul /* Mod5 解析态 8 KiB。不得占用 0xbc9e000：该窗是 texture149 缓存，地图加载会把 magic 0x149ca714 / serial 写进首字段，若当作 n_rules 越界读会 SIGSEGV */
#define JL_FACTION_RUNTIME2913 0xbca2000ul /* 24 KiB transient faction execution/quote state; persistent facts use world receipts. */
#define JL_UNDO178 0xbca8000ul /* Entire 32 KiB undo snapshot reservation, not a free tail gap. */
#define JL_DIFFICULTY2918 0xbcb0000ul /* 4 KiB; follows the entire 32 KiB undo178 reservation. */
#define JL_AI2918 0xbcb1000ul /* 16 KiB maximum transient decision cache; never persisted. */
#define JL_NATIONAL_REWARDS2918 0xbcb5000ul /* 16 KiB reserved for bounded reward/UI transaction state. */
#define JL_ARMY_IDENTITY2918 0xbcb9000ul /* 4 KiB maximum synchronous recruitment row scope. */
#define JL_STAGE_REWARD2918 0xbcba000ul /* 4 KiB synchronous stage/HQ reward transaction scope. */
#define JL_OPPONENT2922 0xbcbb000ul /* 4 KiB independent opponent preference/current-world status. */
#define JL_AI_PLAYER2922 0xbcbc000ul /* 16 KiB bounded optional conquest opponent runtime. */
#define JL_MAP_ART2922 0xbcc0000ul /* 64 KiB bounded visible-map label/transition cache; no save data. */
#define JL_MENU_THEME2922 0xbcd0000ul /* 256 B menu-only presentation preferences/runtime. */
#define JL_MUSIC_SHUFFLE2922 0xbcd1000ul /* 512 B scene-only music shuffle state; no game RNG/save fields. */
#define JL_ANANKE_SAVE_UI 0xbcd2000ul /* 4 KiB transient in-game Local Save modal state. */
#define JL_ACQUISITION2928 0xbcd4000ul /* 16 KiB transient read-only catalogue UI; no save fields. */
#define JL_MAP_OVERVIEW2936 0xbcd8000ul /* 32 KiB transient badge layout/hit map; never persisted. */
#define JL_EQUIPMENT_GROWTH2937 0xbce0000ul /* 128 KiB bounded original-format growth records/counters/costs. */
#define JL_END72 0xbd00000ul /* Build checks all original ELF segments with 16 KiB page rounding. */
#if !defined(__ASSEMBLER__)
_Static_assert(JL_FACTION_RUNTIME2913+0x6000ul<=JL_UNDO178,"faction/undo state overlap");
_Static_assert(JL_UNDO178+0x8000ul<=JL_DIFFICULTY2918,"undo/difficulty state overlap");
_Static_assert(JL_DIFFICULTY2918+0x1000ul<=JL_AI2918,"difficulty/AI state overlap");
_Static_assert(JL_AI2918+0x4000ul<=JL_NATIONAL_REWARDS2918,"AI/rewards state overlap");
_Static_assert(JL_NATIONAL_REWARDS2918+0x4000ul<=JL_ARMY_IDENTITY2918,"rewards/army identity state overlap");
_Static_assert(JL_ARMY_IDENTITY2918+0x1000ul<=JL_STAGE_REWARD2918,"army/stage reward state overlap");
_Static_assert(JL_STAGE_REWARD2918+0x1000ul<=JL_OPPONENT2922,"stage reward/opponent state overlap");
_Static_assert(JL_OPPONENT2922+0x1000ul<=JL_AI_PLAYER2922,"opponent/player AI state overlap");
_Static_assert(JL_AI_PLAYER2922+0x4000ul<=JL_MAP_ART2922,"player AI/map rendering state overlap");
_Static_assert(JL_MAP_ART2922+0x10000ul<=JL_MENU_THEME2922,"map/menu presentation state overlap");
_Static_assert(JL_MENU_THEME2922+0x100ul<=JL_MUSIC_SHUFFLE2922,"menu/music state overlap");
_Static_assert(JL_MUSIC_SHUFFLE2922+0x200ul<=JL_ANANKE_SAVE_UI,"music/ananke save UI overlap");
_Static_assert(JL_ANANKE_SAVE_UI+0x1000ul<=JL_ACQUISITION2928,"ananke save UI/acquisition overlap");
_Static_assert(JL_ACQUISITION2928+0x4000ul==JL_MAP_OVERVIEW2936,"acquisition/overview overlap");
_Static_assert(JL_MAP_OVERVIEW2936+0x8000ul==JL_EQUIPMENT_GROWTH2937,"overview 32 KiB window/end mismatch");
_Static_assert(JL_EQUIPMENT_GROWTH2937+0x20000ul==JL_END72,"growth state/end mismatch");
_Static_assert(JL_MUSIC_SHUFFLE2922+0x200ul<=JL_END72,"music state exceeds mapped end");
#endif
#endif
