#ifndef CITY_RECRUITMENT_ROSTER2930_H
#define CITY_RECRUITMENT_ROSTER2930_H
typedef struct {unsigned long row; unsigned id,kind;} CRListedArmy2930;
typedef struct {CRListedArmy2930 army[80];unsigned count;} CRRoster2930;
typedef struct {
    unsigned id,variant;
    unsigned short gold,industry,population;
    unsigned char quality,city_level,army_pic,reserved[3];
} CRUnitCost2930;
typedef struct {unsigned signature,count;CRUnitCost2930 fees[];} CRCatalogue2930;
_Static_assert(sizeof(CRUnitCost2930)==20,"district unit index record");
unsigned city_recruit_roster2930(unsigned long,unsigned long,unsigned long,CRRoster2930*);
void city_recruit_label2930(unsigned long,unsigned,char*,unsigned);
void city_recruit_tech_name2930(unsigned long,unsigned,char*,unsigned);
unsigned city_recruit_tech2930(unsigned long,unsigned long,unsigned long);
#endif
