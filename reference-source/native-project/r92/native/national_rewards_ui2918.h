#ifndef CROWNLESS_NATIONAL_REWARDS_UI2918_H
#define CROWNLESS_NATIONAL_REWARDS_UI2918_H
int national_rewards_ui_open2918(unsigned long scene,unsigned long base);
int national_rewards_ui_back2918(unsigned long scene,unsigned long base);
int national_rewards_ui_modal2918(unsigned long scene,unsigned long base);
void national_rewards_ui_tick2918(unsigned long scene,unsigned long base);
/* Narrow kb2912-owned accessors; reject stale scene/form/era selections. */
int kb2912_reward_context2918(unsigned long scene,unsigned *era,unsigned *country);
void kb2912_reward_stock2918(unsigned long scene,unsigned long base);
void kb2912_reward_label2918(unsigned long scene,char *out,unsigned cap);
void kb2912_contain_rect(const float *in,float *out);
#endif
