#ifndef CROWNLESS_COUNTRY_FIT106
#define CROWNLESS_COUNTRY_FIT106
#include <stdint.h>
#include <stddef.h>

/* The CM07 asset is little-endian and byte-addressed. No pointers inside it. */
typedef struct {
    const uint8_t *section[7];
    uint32_t count[7];
    uint16_t low, high;
} CountryFit106;
typedef struct {
    int tier; /* 0 high, 1 medium, 2 low, 3 insufficient */
    int q;
    uint8_t strongest[2]; /* one-based ability indices */
} CountryTier106;
typedef unsigned char *(*CountryDigest106)(const unsigned char *,size_t,unsigned char *);

int country_fit_open106(CountryFit106 *out,const uint8_t *bytes,size_t size,CountryDigest106 sha);
const uint8_t *country_fit_row106(const CountryFit106 *table,uint32_t scenario,uint32_t row_id);
const uint8_t *country_fit_general106(const CountryFit106 *table,uint32_t general);
CountryTier106 country_fit_tier106(const CountryFit106 *t,const uint8_t *row,const uint8_t *general,const int stars[8]);
int country_fit_quantize106(uint64_t num,uint64_t den);
int country_fit_grade106(const CountryFit106 *t,int q);
const char *country_fit_trait106(const CountryFit106 *t,const uint8_t *row,unsigned index,int *technology);
const char *country_fit_name106(const CountryFit106 *t,const uint8_t *row);
uint32_t country_fit_den106(const uint8_t *row);
uint16_t country_fit_weight106(const uint8_t *row,unsigned slot);
#endif
