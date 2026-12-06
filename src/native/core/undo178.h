#ifndef CROWNLESS_UNDO178_H
#define CROWNLESS_UNDO178_H
/* 撤回移动（悔棋）守卫：原版 Map 撤回记录 + Crownless 侧的内存快照。
 * 只在内存里；读档、存档、换回合、联机都会清空。不写存档。 */
#include "receipts92.h"
_Static_assert(JL_UNDO178 >= JL_FACTION_OPS + 0x2000ul && JL_UNDO178 + 0x8000ul <= JL_END72,"undo178 RW window overlap");
void undo_begin178(R92P map,int src,R92P base);
void undo_moved178(R92P map,int dst,R92P base);
int undo_run178(R92P map,R92P base);
void undo_select_clear178(R92P map,R92P base);
void undo_tick178(R92P base);
/* 不可逆事件：攻击、任意单位掉血、剧情标记、占领奖励等。 */
void undo_irreversible178(R92P base,R92U reason);
/* 撤回执行期间为 1：history_move92 不再记移动，剧情观察者跳过。 */
int undo_in_progress178(R92P base);
/* 撤回就绪后：其他单位落位/归属被别的操作改动 => 不可再撤。 */
void undo_move178(R92P army,R92P next,R92P base);
void undo_owner178(R92P area,R92P base);
/* receipts92 发布前调用（只在非 HOST 构建）。 */
void undo_receipts178(Receipts92 *s);
/* 存档、读档：清掉撤回记录（只动内存）。 */
void undo_reset178(R92P base,int touch_map);
#endif
