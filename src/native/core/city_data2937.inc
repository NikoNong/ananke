/* Read-only presentation for the original SceneCity. No economy or save state
 * is written. FacilitySettings loader 1885b0..18866c binds Stage production at
 * +40/+44/+48 and Conquer production at +4c/+50/+54. The reference v3 left
 * card asks for their current built-level sum, including the city itself. */
static char *ad_city_number2937(char *out,long value,int positive){
 unsigned long n;if(value<0){*out++='-';n=(unsigned long)(-value);}else{if(positive)*out++='+';n=(unsigned long)value;}
 char rev[24];unsigned count=0;do{rev[count++]=(char)('0'+n%10);n/=10;}while(n&&count<sizeof(rev));
 while(count)*out++=rev[--count];*out=0;return out;
}
static void ad_city_value2937(A b,A root,const char*id,long value,int valid,int plus){
 A label=find165(b,root,id);if(!label)return;
 char out[40];if(valid)ad_city_number2937(out,value,plus);else out[0]=0;
 ad_facility_text(b,label,out);capacity_vis2926(b,label,valid);
}
static const char *ad_city_name2937(A b,A kernel,A area){
 int id=capacity_int2926(area,0x198);if(id<=0||id>65535)return 0;
 char key[40],*end=capacity_copy2926(key,"battle_cityname_");
 if(id<100)*end++='0';if(id<10)*end++='0';capacity_num2926(end,(unsigned)id);
 const char *text=((const char*(*)(A,const char*))(b+0x1de71c))(kernel,key);
 return text&&*text&&!ad_same_facility_text(text,key)?text:0;
}
static void ad_city_level2937(A b,A slot,unsigned level){
 static const char roman[13][5]={"","I","II","III","IV","V","VI","VII","VIII","IX","X","XI","XII"};
 A badge=find165(b,slot,"ad_facility_level2937"),label=find165(b,badge,"ad_facility_level_text2937");
 char value[16];const char *text="";
 if(level<13)text=roman[level];else if(level<=128){capacity_num2926(value,level);text=value;}
 ad_facility_text(b,label,text);capacity_vis2926(b,badge,level>0&&level<=128);
}
/* Keep this new read-only presenter out of the densely packed .extra147.
 * .text.* already belongs to the audited primary allocation; no new map. */
__attribute__((noinline,section(".text.ui_city2937")))
static void ad_city_data2937(A form,A b,A city,A facilities){
 A kernel=clean(((A(*)(void))(b+0x1dcb3c))());
 A scene=kernel?((A(*)(A,const char*))(b+0x1df63c))(kernel,"SceneCity"):0;
 int valid=scene&&capacity_ptr2926(scene,8)==kernel&&capacity_ptr2926(scene,0x60)==clean(form);
 A area=valid?capacity_ptr2926(scene,0x278):0,building=capacity_ptr2926(area,0xe8);
 A cfg=capacity_ptr2926(building,0x80),army=capacity_ptr2926(building,0xd8);
 valid=valid&&area&&building&&cfg&&capacity_int2926(cfg,4)==7;
 const char *name=valid?ad_city_name2937(b,kernel,area):0;
 if(!name&&valid)name=ad_label_text(b,find165(b,city,"lbl_facility_name"));
 ad_facility_text(b,find165(b,city,"ad_city_name2937"),name?name:"");
 ad_facility_text(b,find165(b,facilities,"ad_city_tray_name2937"),name?name:"");
 int hp=capacity_int2926(army,0x44),maxhp=capacity_int2926(army,0x48);
 int hpvalid=valid&&army&&hp>=0&&maxhp>0;
 ad_city_value2937(b,city,"ad_city_value0",hp,hpvalid,0);
 ad_city_value2937(b,city,"ad_city_value1",maxhp,hpvalid,0);
 int used=valid?((int(*)(A))(b+0x1fb654))(building):0;
 int cap=valid?((int(*)(A))(b+0x1fb59c))(building):0;
 A count=find165(b,city,"ad_city_value2");char line[192];line[0]=0;
 if(valid&&used>=0&&used<=999&&cap>=0&&cap<=999){
  char *p=capacity_num2926(line,(unsigned)used);*p++='/';capacity_num2926(p,(unsigned)cap);
 }
 ad_facility_text(b,count,line);
 unsigned mode=valid?((unsigned(*)(A,const char*))(b+0x1ddc9c))(kernel,"BattleMode"):0;
 unsigned offset=mode==2?0x4cu:0x40u;long produce[3]={0,0,0};
 static const char slots[][32]={"group_market","group_industrial_zone","group_farm","group_university","group_palace","group_military_academy"};
 for(unsigned type=1;type<=7;type++){
  A row=valid?capacity_ptr2926(building,0x48+8*type):0;
  unsigned level=(unsigned)capacity_int2926(row,8);
  if(!row||capacity_int2926(row,4)!=(int)type||level>128)row=0;
  if(type<=6)ad_city_level2937(b,find165(b,facilities,slots[type-1]),row?level:0);
  if(row)for(unsigned r=0;r<3;r++)produce[r]+=capacity_int2926(row,offset+4*r);
 }
 for(unsigned r=0;r<3;r++){char id[]="ad_city_value3";id[13]=(char)('3'+r);ad_city_value2937(b,city,id,produce[r],valid&&(mode==1||mode==2),1);}
 int english=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 ad_facility_text(b,find165(b,city,"ad_city_note2937"),english?"Base output / turn":"基础产出 / 回合");
 char *end=line;line[0]=0;
 if(valid&&hpvalid){
  end=capacity_copy2926(end,"HP ");end=ad_city_number2937(end,hp,0);*end++='/';end=ad_city_number2937(end,maxhp,0);
  end=capacity_copy2926(end,english?"     Facilities ":"     设施 ");end=ad_city_number2937(end,used,0);*end++='/';end=ad_city_number2937(end,cap,0);
 }
 ad_facility_text(b,find165(b,facilities,"ad_city_tray_summary2937"),line);
}
