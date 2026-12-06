#ifndef MUSIC_SHUFFLE2922_H
#define MUSIC_SHUFFLE2922_H
enum { MUSIC_MENU2922=0,MUSIC_MAP2922=1,MUSIC_BATTLE2922=2,MUSIC_GALLERY2922=3,MUSIC_ERA2922=4 };
unsigned music_shuffle2922_pick(unsigned long base,unsigned group,unsigned playing,int advance);
int music_shuffle2922_contains(unsigned group,unsigned cue);
#endif
