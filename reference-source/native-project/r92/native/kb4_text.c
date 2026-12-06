/* KB-4: ew6_ui_910b155d8709 / ew6_ui_e7a0c3d1e2ec go through 0x184402c, which
 * returns a hardcoded Chinese string and overrides the dictionary. Wrap the
 * two call sites so a dictionary hit (overhaul / current language) wins.
 * PC-relative only; no pointer tables in rodata. */
#pragma clang section text=".text147" rodata=".rodata147"
typedef unsigned long A;
extern A ui_base50(void);

static int same_key(const char *a,const char *b){
 if(!a||!b)return 0;
 while(*a&&*a==*b){a++;b++;}
 return *a==*b;
}

__attribute__((used)) const char *kb4_text_entry(const char *key){
 A b=ui_base50();
 if(key&&(same_key(key,"ew6_ui_910b155d8709")||same_key(key,"ew6_ui_e7a0c3d1e2ec"))){
  A k=((A(*)(void))(b+0x1dcb3c))();
  const char *t=k?((const char*(*)(A,const char*))(b+0x1de71c))(k,key):0;
  if(t&&*t&&!same_key(t,key))return t;
 }
 return ((const char*(*)(const char*))(b+0x184402c))(key);
}
