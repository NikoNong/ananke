#ifndef CW_MENU_CATALOG_H
#define CW_MENU_CATALOG_H
#define CW_NUM_THEMES 7u
static const char cw_names[7][2][32]={{"帝都余烬","Imperial Ashes"},
{"金角暮色","Golden Horn at Dusk"},
{"风雪长征","The Winter March"},
{"勒班陀之晨","Morning at Lepanto"},
{"圣冠加冕","The Holy Coronation"},
{"雷夜孤堡","The Stormbound Keep"},
{"罗马肇始","The Founding of Rome"}};
static const unsigned short cw_crops[7][5][4]={{{40,0,960,720},{26,0,1080,720},{16,0,1152,720},{0,0,1280,720},{0,60,1280,576}},
{{0,0,960,720},{190,0,1080,720},{115,0,1152,720},{0,0,1280,720},{0,72,1280,576}},
{{0,0,960,720},{0,0,1080,720},{0,0,1152,720},{0,0,1280,720},{0,96,1280,576}},
{{40,0,960,720},{26,0,1080,720},{16,0,1152,720},{0,0,1280,720},{0,80,1280,576}},
{{60,0,960,720},{39,0,1080,720},{24,0,1152,720},{0,0,1280,720},{0,24,1280,576}},
{{8,30,888,666},{170,0,1080,720},{104,0,1152,720},{0,0,1280,720},{0,40,1280,576}},
{{135,0,960,720},{20,0,1080,720},{85,0,1152,720},{0,0,1280,720},{0,30,1280,576}}};
static const unsigned cw_label_colors[7]={0xffb4d9efu,0xffc1e3f4u,0xfff5f0eau,0xffd8ebf3u,0xffa8e4f7u,0xffeae0d5u,0xff121e6eu};
static unsigned cw_step(unsigned choice,int step){return step<0?(choice+6u)%7u:(choice+1u)%7u;}
#endif
