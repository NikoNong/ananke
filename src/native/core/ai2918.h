#ifndef CROWNLESS_AI2918_H
#define CROWNLESS_AI2918_H
typedef unsigned long AIBase2918;
unsigned int ai2918_plan_begin(AIBase2918 planner,AIBase2918 source,AIBase2918 base);
void ai2918_plan_end(unsigned int token,AIBase2918 base);
AIBase2918 ai2918_get_army(AIBase2918 area,AIBase2918 caller,AIBase2918 base);
AIBase2918 ai2918_get_garrison(AIBase2918 area,AIBase2918 caller,AIBase2918 base);
void ai2918_filter_targets(AIBase2918 map,int source,AIBase2918 outputVector,AIBase2918 base);
/* Called after the original score. These functions never add legal actions,
 * move a unit, spend resources, consume RNG, or read pending settings. */
int ai2918_attack_score(AIBase2918 planner,int source,int target,int destination,
                        int original,AIBase2918 base);
int ai2918_move_score(AIBase2918 planner,AIBase2918 source,AIBase2918 destination,
                      int original,AIBase2918 base);
#endif
