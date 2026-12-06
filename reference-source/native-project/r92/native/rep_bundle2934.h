#ifndef CROWNLESS_REP_BUNDLE2934_H
#define CROWNLESS_REP_BUNDLE2934_H
#define REP_BUNDLE_TRADE2934 1u
#define REP_BUNDLE_PARTNER2934 2u
#define REP_BUNDLE_MARRIAGE2934 4u
#define REP_BUNDLE_ALLIANCE2934 8u
#define REP_BUNDLE_PASSAGE2934 16u
#define REP_BUNDLE_PEACE2934 32u
/* Bit64 was a draft aid clause and is intentionally unsupported. Aid is an independent action. */
typedef struct { unsigned peer,giveGold,takeGold,offerBits,requestBits,round,revision; } RepBundle2934;
/* attitude is the recipient's base opinion. Sum all five signed reasons for
 * the displayed utility; acceptance is the clamped chance after treaty costs. */
typedef struct { unsigned valid,acceptance; int attitude,trust,interests,balance,warPressure; unsigned fee; } RepBundleQuote2934;
int rep_bundle_quote2934(unsigned long,const RepBundle2934*,RepBundleQuote2934*,unsigned long);
int rep_bundle_decide2934(unsigned long,const RepBundle2934*,unsigned long);
int rep_aid_decide2934(unsigned long,unsigned,unsigned,unsigned,unsigned,unsigned long);
int rep_treasury2934(unsigned long,unsigned,unsigned long);
int rep_display_score2934(unsigned long,unsigned,unsigned long);
int rep_display_attitude2934(unsigned long,unsigned,unsigned long);
#endif
