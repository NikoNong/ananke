#ifndef CROWNLESS_EAST95_TILES_H
#define CROWNLESS_EAST95_TILES_H
/* Published city keys on world 5 are row-major. New eastern columns have an
 * independent column-major key so past city/country objectives keep their ID. */
static inline unsigned east95_x(unsigned key){
 return key<15900u ? key%159u : 159u+(key-15900u)/100u;
}
static inline unsigned east95_y(unsigned key){
 return key<15900u ? key/159u : (key-15900u)%100u;
}
static inline unsigned east95_area_index(unsigned map,unsigned key){
 if(map==5u)return key<15900u ? key : ~0u;
 if(map!=95u||key>=17100u)return ~0u;
 return east95_y(key)*171u+east95_x(key);
}
#endif
