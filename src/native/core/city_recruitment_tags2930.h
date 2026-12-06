#ifndef CITY_RECRUITMENT_TAGS2930_H
#define CITY_RECRUITMENT_TAGS2930_H
/* Read-only positions of eligible map labels returned by the live viewport. */
#define CR_TAGS2930 16
typedef struct {int x,y,role;} CRTag2930;
typedef struct {unsigned count;int center_x,center_y;CRTag2930 spot[CR_TAGS2930];} CRTags2930;
#endif
