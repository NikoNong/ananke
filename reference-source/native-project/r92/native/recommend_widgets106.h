#ifndef CROWNLESS_RECOMMEND_WIDGETS106
#define CROWNLESS_RECOMMEND_WIDGETS106
typedef unsigned long RP92;
typedef unsigned int RU92;
RP92 child92(RP92 form,const char *name,RP92 base);
void show92(RP92 form,const char *name,int visible,RP92 base);
void text92(RP92 form,const char *name,const char *text,RP92 base);
const char *string92(RP92 upstream_string);
RU92 append92(char *dst,RU92 at,RU92 capacity,const char *source);
RU92 number92(char *dst,RU92 at,RU92 capacity,RU92 value);
void widget92(char *dst,const char *prefix,RU92 index);
int open_general_info106(RP92 kernel,RP92 general,RP92 base);
#endif
