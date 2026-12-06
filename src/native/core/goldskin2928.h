#ifndef CROWNLESS_GOLDSKIN2928_H
#define CROWNLESS_GOLDSKIN2928_H
typedef unsigned long GoldPtr2928;
enum {GS_ART2928,GS_TRAIT2928,GS_PRICE2928,GS_EPITHET2928,GS_SOURCE2928};
const void *gold_field2928(unsigned id,unsigned selector,int english);
unsigned gold_role2928(unsigned id);
unsigned gold_owner2928(unsigned skin);
GoldPtr2928 gold_local_actor2928(GoldPtr2928 kernel,unsigned owner,GoldPtr2928 base);
int gold_actor_owned2928(GoldPtr2928 kernel,GoldPtr2928 general,unsigned owner,GoldPtr2928 base);
GoldPtr2928 gold_prepare_pose2928(GoldPtr2928 kernel,GoldPtr2928 general,unsigned owner,unsigned id,GoldPtr2928 base);
void gold_invalidate_deployed2928(GoldPtr2928 base);
void gold_seen_general2928(GoldPtr2928 label,GoldPtr2928 general,GoldPtr2928 base);
void gold_sync_deployed2928(GoldPtr2928 kernel,GoldPtr2928 base);
void gold_intrinsic_cast2928(GoldPtr2928 army,unsigned family,GoldPtr2928 base);
#endif
