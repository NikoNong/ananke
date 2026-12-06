
#ifndef CW_COUNTRY_SHEET_GEOMETRY
#define CW_COUNTRY_SHEET_GEOMETRY
/* The text engine measures in the same GUI coordinate space as the ScrollViewer. */
static float cw_complete_lines(float room,float line,float text){
 if(!(line>0.f&&line<4096.f&&room>=line&&room<32768.f))return 0.f;
 /* Account for raster rounding of a single printed line using the measured paragraph. */
 if(text>=line&&text<32768.f){
  unsigned lines=(unsigned)(text/line+.5f);
  if(lines){float pitch=text/(float)lines;if(pitch>=.92f*line&&pitch<=1.08f*line)line=pitch;}
 }
 unsigned rows=(unsigned)((room+.001f)/line);
 return (float)rows*line;
}
static float cw_inside_edge(float extent,float item,float pad){float p=extent-item-pad;return p<0.f?0.f:p;}
#endif
