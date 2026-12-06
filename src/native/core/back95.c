/* r95: Android back first closes an open Crownless overlay (intrinsic panel,
 * then appointment guide) before the scene's own back handler runs. */
#include "native_layout72.h"
#include "raven_orders138.h"
#include "raven_routes139.h"
#include "raven_extract140.h"
#include "faction_details2913.h"
#include "campaign_mission2922.h"
typedef unsigned long B95P;
extern B95P ui_base50(void);
extern int rep_back124(B95P scene,B95P kernel,B95P b);
extern int active_back95(B95P scene,B95P kernel,B95P b);
extern int recommend_back95(B95P scene,B95P kernel,B95P b);
extern int country_back106(B95P scene,B95P kernel,B95P b);
extern int equipment_back107(B95P scene,B95P kernel,B95P b);
extern int country_back147(B95P scene,B95P kernel,B95P b);
extern int kb2912_country_back(B95P scene,B95P kernel,B95P b);
extern int kb2913_country_picker_back(B95P scene,B95P kernel,B95P b);
extern int settings_back155(B95P scene,B95P kernel,B95P b);
extern int dispatch_back162(B95P scene,B95P kernel,B95P b);
int crownless_back95(B95P scene,B95P kernel){
 B95P b=ui_base50();
 if(scene<0x10000||(scene&7)||!kernel)return 0;
 if(settings_back155(scene,kernel,b))return 1;
 if(rep_back124(scene,kernel,b))return 1;
 if(faction_battle_back2922(scene,b))return 1;
 if(dispatch_back162(scene,kernel,b))return 1;
 if(kb2913_country_picker_back(scene,kernel,b))return 1;
 if(kb2912_country_back(scene,kernel,b))return 1;
 if(country_back147(scene,kernel,b))return 1;
 if(campaign_mission_back2922(scene,kernel,b))return 1;
 if(raven_extract_back140(scene,kernel,b)||raven_routes_back139(scene,kernel,b)||raven_orders_back138(scene,kernel,b))return 1;
 if(equipment_back107(scene,kernel,b))return 1;
 if(active_back95(scene,kernel,b))return 1;
 if(recommend_back95(scene,kernel,b))return 1;
 return country_back106(scene,kernel,b);
}
