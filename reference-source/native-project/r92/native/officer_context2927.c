/* The label setter receives the stock GeneralConfig::Name character buffer.
 * At these inspected return addresses the caller also retains its actual General.
 * Matching both prevents a scenario officer from borrowing a namesake's skin.
 */
#include "goldskin2928.h"
typedef unsigned long Address2927;
extern void officer_label_instance2927(Address2927 label, Address2927 general, Address2927 base);
static Address2927 clean_context2927(Address2927 address){return address & 0x00fffffffffffffful;}
static Address2927 ptr_context2927(Address2927 object,unsigned offset){
    return clean_context2927(*(const Address2927 *)(object+offset));
}
__attribute__((used,visibility("hidden"))) void officer_real_context2927(
    Address2927 label,Address2927 input,Address2927 base,const Address2927 *saved,
    Address2927 original24,Address2927 original27){
    Address2927 caller=clean_context2927(saved[1])-base;
    Address2927 general;
    /* saved[2..5] are the original x19, x20, x21, x22 captured by both setters. */
    switch(caller){
        case 0x26e3f0: general=saved[5];break; /* current army's general */
        case 0x1d40b4: general=saved[2];break; /* shared detail/photo card */
        case 0x2961dc: general=original24;break; /* stock HQ row */
        case 0x7740460:
            /* HQ's displayed-skin adapter is the sole caller of this wrapper.
             * It saves LR on top of the caller's stack, then tail-binds its ribbon. */
            if(clean_context2927(saved[6])-base!=0xaf7910)return;
            general=original27;break;
        case 0x8100150: general=saved[4];break; /* later HQ/recruitment binder: x21 = input General */
        default:return;
    }
    general=clean_context2927(general);
    if(!label || !input || !general)return;
    Address2927 config=ptr_context2927(general,0x78);
    if(!config)return;
    const Address2927 name=config+0x20;
    const Address2927 buffer=(*(const unsigned char *)name&1)?ptr_context2927(config,0x30):name+1;
    if(clean_context2927(input)!=buffer)return;
    officer_label_instance2927(label,general,base);
    if(caller==0x1d40b4)gold_seen_general2928(label,general,base);
}
