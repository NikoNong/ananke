#ifndef CROWNLESS_SKILL_LEVEL_BADGE_2930_H
#define CROWNLESS_SKILL_LEVEL_BADGE_2930_H

/* M10 reserves the word for a rank-I signature that cannot progress.
 * Rank-III copies and learned ranks continue to display their actual level. */
static inline int fixed_signature_badge2930(unsigned id,unsigned level,unsigned level_max){
    return id>=870000u && id<=873999u && level==1u && level_max==0u;
}
static inline const char* fixed_signature_word2930(int english){
    return english?"Unique":"专属";
}

#endif
