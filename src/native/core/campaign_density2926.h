#ifndef CAMPAIGN_DENSITY2926_H
#define CAMPAIGN_DENSITY2926_H
/* The actual Android window dimensions are reported in pixels in either orientation.
 * Only decoded art density changes. Layout continues in design units. */
static unsigned campaign_high_density2926(unsigned long base){
 unsigned long k=((unsigned long(*)(void))(base+0x1dcb3c))();
 if(!k)return 0;
 int w=*(int*)(k+0x60),h=*(int*)(k+0x64);
 return (w>=1280&&h>=720)||(h>=1280&&w>=720);
}
#endif
