/* Repair only the proven Silent King / Great Lighthouse ID collision.
 * Called after the normal GeneralArgs load through skills_load98; identity
 * decoding remains owned by that caller. Appearance, learned skills, levels,
 * equipment and the source save are untouched. Buildings have no General
 * identity 10033 and cannot enter this path. There is deliberately no 41134
 * conversion: an old Tiger/Archer origin cannot be inferred safely. */
typedef unsigned long P2917;
typedef unsigned U2917;
static P2917 clean2917(P2917 p){return p&0x00fffffffffffffful;}
static int ptr_ok2917(P2917 p){return p>=65536ul&&!(p&7ul);}
int upstream_conflicts_repair2917(P2917 raw,U2917 owner,P2917 b){
 P2917 g=clean2917(raw);
 if(owner!=10033u||!ptr_ok2917(g))return 0;
 P2917 raw_first=*(P2917*)(g+0xb0),first=clean2917(raw_first);
 P2917 last=clean2917(*(P2917*)(g+0xb8));
 P2917 cap=clean2917(*(P2917*)(g+0xc0));
 if(!ptr_ok2917(first)||last<first||cap<last||(last-first)%8ul||
    (cap-first)%8ul||last-first>64ul||cap-first>65536ul)return 0;
 U2917 n=(U2917)((last-first)/8ul),found=0,has_new=0;
 for(U2917 i=0;i<n;i++){
  P2917 skill=clean2917(((P2917*)first)[i]);
  if(skill&&!ptr_ok2917(skill))return 0;
  if(skill){U2917 id=*(U2917*)skill;found|=id==22001u;has_new|=id==872002u;}
 }
 if(!found)return 0;
 P2917 game=clean2917(((P2917(*)(void))(b+0x1dcb3c))());
 if(!ptr_ok2917(game))return 0;
 P2917 config=clean2917(*(P2917*)(game+0x168));
 if(!ptr_ok2917(config))return 0;
 P2917 replacement=((P2917(*)(P2917,U2917))(b+0x19bea4))(config,872002u);
 P2917 checked=clean2917(replacement);
 if(!ptr_ok2917(checked)||*(U2917*)checked!=872002u||
    *(U2917*)(checked+0x20)!=220u||*(U2917*)(checked+0x28)!=6u)return 0;
 U2917 out=0,changes=0;
 for(U2917 i=0;i<n;i++){
  P2917 value=((P2917*)first)[i],skill=clean2917(value);
  if(skill&&*(U2917*)skill==22001u){
   changes++;
   if(has_new)continue;
   value=replacement;has_new=1;
  }
  ((P2917*)first)[out++]=value;
 }
 for(U2917 i=out;i<n;i++)((P2917*)first)[i]=0;
 /* Preserve the allocator tag across all three vector pointers. Only our
  * validation/access arithmetic uses clean addresses. */
 *(P2917*)(g+0xb8)=raw_first+8ul*out;
 return (int)changes;
}
