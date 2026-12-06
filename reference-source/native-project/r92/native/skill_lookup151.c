/* SkillSettings::GetByTypeAndLevel's upstream vector only covers Types 1..47.
 * Extended original/Crownless types live in the ID map instead. Using them as
 * vector indices corrupts reads in General::GetSpentMedals at startup, and in
 * reset/level-selection callers. Preserve the ordinary vector path and resolve
 * extensions from the loaded map, without changing any save or learned skill.
 */
typedef unsigned long P151;
static P151 clean151(P151 p){return p&0x00fffffffffffffful;}
static int valid151(P151 p){return p>=65536 && !(p&7);}
static P151 ptr151(P151 p){return clean151(*(P151 *)p);}

__attribute__((used,section(".text147")))
P151 skill_type_level151(P151 cfg,int type,int level){
 cfg=clean151(cfg);
 if(!valid151(cfg)||type<=0||level<0)return 0;
 if(type<=47){
  P151 v=cfg+0x18f8+(P151)type*24;
  P151 first=ptr151(v),last=ptr151(v+8),cap=ptr151(v+16);
  if(!valid151(first)||last<first||cap<last||(last-first)%8||cap-first>65536)return 0;
  if((P151)level>=(last-first)/8)return 0;
  return *(P151 *)(first+(P151)level*8);
 }
 /* libc++ unordered_map node chain, populated by the real SkillSettings
  * loader. No cache: reloading/replacing the config cannot leave stale rows.
  * Duplicate extended types prefer the lowest existing ID, so authored clones
  * cannot shadow the original family in refund/learning calculations. */
 P151 node=ptr151(cfg+0x18f8),count=*(P151 *)(cfg+0x1900),best=0;
 unsigned bestId=0xffffffffu;
 if(count>65536)return 0;
 for(P151 i=0;node&&i<count;i++){
  if(!valid151(node))return 0;
  P151 rawRow=*(P151 *)(node+24),row=clean151(rawRow);
  if(valid151(row)&&*(int *)(row+0x20)==type&&*(int *)(row+0x28)==level){
   unsigned id=*(unsigned *)row;
   if(id<bestId){best=rawRow;bestId=id;}
  }
  node=ptr151(node);
 }
 return best;
}
