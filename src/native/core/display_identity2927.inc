/* Binding always compares a live manager row with its authenticated three strings.
 * An outfit, temporary preview or detached duplicate cannot borrow another row's ability. */
static DU92 source_id2927(DU92 key){
 return key<DISPLAY_ROWS92?display_rows92[key].id:intrinsic_sources2927[key-DISPLAY_ROWS92].id;
}
static int source_matches2927(DP92 cfg,DU92 key){
 if(key<DISPLAY_ROWS92)return valid92(cfg,display_rows92+key);
 const IntrinsicSource2927 *r=intrinsic_sources2927+(key-DISPLAY_ROWS92);
 return *(DU92 *)cfg==r->id&&equal92(string92(cfg+8),r->name)&&equal92(string92(cfg+32),r->english)&&equal92(string92(cfg+56),r->photo);
}
static DU92 source_key2927(DP92 cfg){
 DU92 id=*(DU92 *)cfg,lo=0,hi=IDENTITY_KEYS2927;
 while(lo<hi){DU92 m=lo+(hi-lo)/2;if(source_id2927(identity_keys2927[m])<id)lo=m+1;else hi=m;}
 for(;lo<IDENTITY_KEYS2927;lo++){
   DU92 key=identity_keys2927[lo];if(source_id2927(key)!=id)break;
   if(source_matches2927(cfg,key))return key+1;
 }
 return 0;
}
static DP92 clean2927(DP92 ptr){return ptr&0x00fffffffffffffful;}
static void register_source2927(DisplayState92*s,DP92 cfg,DU92 row,DU92 key){
 DU92 start=hash2927(cfg);
 for(DU92 off=0;off<BINDING_CAP2927;off++){
  SourceBinding2927 *slot=&s->bindings[(start+off)&(BINDING_CAP2927-1)];
  if(!slot->cfg){slot->cfg=cfg;slot->row=row;slot->key=key;return;}
  if(slot->cfg==cfg)return;
 }
 s->overflow=1;
}
static DU92 registered2927(DisplayState92 *s,DP92 cfg){
 DU92 start=hash2927(cfg);
 for(DU92 off=0;off<BINDING_CAP2927;off++){
  const SourceBinding2927 *slot=&s->bindings[(start+off)&(BINDING_CAP2927-1)];
  if(!slot->cfg)break;
  if(slot->cfg!=cfg)continue;
  return clean2927(((DP92*)s->begin)[slot->row])==cfg&&source_matches2927(cfg,slot->key-1)?slot->key:0;
 }
 if(s->overflow){
  for(DU92 j=0;j<s->count;j++)if(clean2927(((DP92*)s->begin)[j])==cfg)return source_key2927(cfg);
 }
 return 0;
}
static DisplayState92 *context92(DP92 base){
 DP92 game=clean2927(pointer92(base,0x94edc0));if(!game)return 0;
 DP92 manager=clean2927(pointer92(game,0x168));if(!manager)return 0;
 DP92 begin=clean2927(pointer92(manager,0x1878)),end=clean2927(pointer92(manager,0x1880));
 if(!begin||end<=begin||(end-begin)%8||(end-begin)/8>0xffffffffu)return 0;
 DisplayState92 *s=(void *)(base+DISPLAY_STATE92);
 if(s->initialized&&s->manager==manager&&s->begin==begin&&s->end==end)return s;
 s->initialized=0;s->manager=manager;s->begin=begin;s->end=end;s->count=(DU92)((end-begin)/8);s->overflow=0;
 for(DU92 i=0;i<BINDING_CAP2927;i++)s->bindings[i]=(SourceBinding2927){0,0,0};
 for(DU92 i=0;i<DISPLAY_CACHE92;i++)s->entries[i]=(DisplayCache92){0,0,0,0};
 for(DU92 i=0;i<s->count;i++){
  DP92 cfg=clean2927(((DP92*)begin)[i]);if(cfg<65536||(cfg&7))continue;
  DU92 key=source_key2927(cfg);if(!key)continue;
  register_source2927(s,cfg,i,key);
  if(key-1<DISPLAY_ROWS92&&display_rows92[key-1].label){
   insert92(s,(DP92)string92(cfg+8),cfg,key-1);insert92(s,(DP92)string92(cfg+32),cfg,key-1);
  }
 }
 s->initialized=1;return s;
}
const char *crownless_text92(const char *text,DP92 base){
 if(!text)return text;DisplayState92 *s=context92(base);if(!s)return text;
 DU92 start=hash92((DP92)text);
 for(DU92 offset=0;offset<DISPLAY_CACHE92;offset++){
  DisplayCache92 *e=&s->entries[(start+offset)&(DISPLAY_CACHE92-1)];
  if(!e->text)return text;if(e->text!=(DP92)text)continue;
  if(e->blocked||registered2927(s,e->cfg)!=e->binding+1)return text;
  return pool92(display_rows92[e->binding].label);
 }
 return text;
}
static DU92 checked_source2927(DP92 cfg,DP92 base){
 cfg=clean2927(cfg);if(cfg<65536||(cfg&7))return 0;
 DisplayState92 *s=context92(base);return s?registered2927(s,cfg):0;
}
const char *crownless_bio92(DP92 cfg,DP92 base){
 DU92 key=checked_source2927(cfg,base);if(!key||key-1>=DISPLAY_ROWS92)return 0;
 DU92 bio=display_rows92[key-1].bio;return bio?pool92(bio):0;
}
unsigned crownless_mechanic92(DP92 cfg,DP92 base){
 DU92 key=checked_source2927(cfg,base);return key&&key-1<DISPLAY_ROWS92?display_rows92[key-1].mechanic:0;
}
unsigned crownless_tactic_alias2927(DP92 cfg,DP92 base){
 DU92 key=checked_source2927(cfg,base);if(!key)return 0;if(key-1<DISPLAY_ROWS92)return old_skin_active2927(key-1);
 return intrinsic_sources2927[key-1-DISPLAY_ROWS92].contract;
}
unsigned crownless_observed_definition136(DP92 cfg,DP92 base){
 DU92 key=checked_source2927(cfg,base);return key&&key-1<DISPLAY_ROWS92&&display_rows92[key-1].id==10137?10137:0;
}

/* Wardrobe runtime clones keep the owner's numerical ID on some existing saves.
 * Admit only a real recorded clone, the signed variant/owner pair and a live
 * matching catalog row. A detached preview pointer cannot satisfy these checks. */
unsigned crownless_cloned_tactic2927(DP92 cfg,DP92 base){
 cfg=clean2927(cfg);if(cfg<65536||(cfg&7))return 0;
 DU92 count=*(DU92*)(base+0x15b0000);
 if(!count||count>256)return 0;
 DP92 *clones=(DP92*)clean2927(pointer92(base,0x1e400a8));
 DU92 *variants=(DU92*)clean2927(pointer92(base,0x1e40050));
 DU92 *owners=(DU92*)clean2927(pointer92(base,0x1e40058));
 if(!clones||!variants||!owners)return 0;
 for(DU92 i=0;i<count;i++){
  if(clean2927(clones[i])!=cfg)continue;
  const DU92 variant=variants[i],owner=owners[i],id=*(DU92*)cfg;
  if(id!=variant&&id!=owner)return 0;
  for(DU92 j=0;j<sizeof(tactic_appearances2927)/sizeof(*tactic_appearances2927);j++){
   const TacticAppearance2927 *entry=tactic_appearances2927+j;
   if(entry->skin!=variant||entry->owner!=owner)continue;
   DisplayState92 *state=context92(base);if(!state)return 0;
   for(DU92 si=0;si<BINDING_CAP2927;si++){
    const SourceBinding2927 *slot=state->bindings+si;
    if(!slot->cfg||!slot->key||source_id2927(slot->key-1)!=variant)continue;
    if(registered2927(state,slot->cfg)==slot->key)return entry->contract;
   }
  }
  return 0;
 }
 return 0;
}
