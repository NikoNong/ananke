/* Exact 12.4 upstream GetConquerCountry entry 0x19eb5c branches to
 * 0x7c44cc0. Calling that original thunk preserves its own era aliases and
 * the original tree lookup. No tree node or returned row is rewritten. */
#include "country_compat2937.h"
__attribute__((used,noinline)) A country_lookup_compat2937(A config,U era,U country){
 A b=ui_base50();
 A (*original)(A,U,U)=(A(*)(A,U,U))(b+0x7c44cc0ul);
 A exact=original(config,era,country);
 if(exact)return exact;
 U alternate=country_alternate2937(era,country);
 return alternate==country?exact:original(config,era,alternate);
}
