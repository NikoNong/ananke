#ifndef CROWNLESS_COUNTRY_COMPAT2937_H
#define CROWNLESS_COUNTRY_COMPAT2937_H
/* Read-only identity aliases for two corrected historical scenarios.
 * Runtime corps IDs, countries in other eras, save bytes and table inventory
 * are deliberately not changed. */
static inline unsigned country_canonical2937(unsigned era,unsigned country){
 if(era==6u&&country==404u)return 125u;
 if(era==25u&&country==760u)return 245u;
 return country;
}
static inline int country_same2937(unsigned era,unsigned a,unsigned b){
 return country_canonical2937(era,a)==country_canonical2937(era,b);
}
static inline unsigned country_alternate2937(unsigned era,unsigned country){
 if(era==6u){if(country==404u)return 125u;if(country==125u)return 404u;}
 if(era==25u){if(country==760u)return 245u;if(country==245u)return 760u;}
 return country;
}
#endif
