#ifndef MENU_THEME2922_H
#define MENU_THEME2922_H
typedef unsigned long MenuThemePtr2922;
void menu_theme_register2922(MenuThemePtr2922);
void menu_theme_controls2922(MenuThemePtr2922,MenuThemePtr2922,float);
int menu_theme_background2922(MenuThemePtr2922,MenuThemePtr2922*,float,float,MenuThemePtr2922,MenuThemePtr2922);
unsigned menu_theme_selected2922(MenuThemePtr2922);
void menu_theme_open2930(MenuThemePtr2922);
/* Explicit main-menu arrow takeover; saved pack/volume remain authoritative. */
void music_menu_theme155(MenuThemePtr2922,unsigned);
#endif
