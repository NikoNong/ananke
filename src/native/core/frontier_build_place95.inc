#include "east95_route_tiles.h"

/* ConquerCountrySettings.BuildPlace contains the published world 5 tile IDs.
 * Its sole game consumer passes each ID directly to the physical area lookup. */
__attribute__((used,noinline,section(".textpresentation2928")))
A frontier_build_place_area95(A map,U key){
    if(map && *(const U *)(map+0x16c)==95u)
        key=east95_area_index(95u,key);
    return ((A(*)(A,U))(ui_base50()+0x1b9948))(map,key);
}
