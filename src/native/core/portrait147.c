#pragma clang section text=".text147" rodata=".rodata147"
typedef unsigned long A;
extern const char *string92(A);
static A clean_portrait(A ptr){return ptr & 0x00fffffffffffffful;}
static int same_portrait(const char *a,const char *b){
    if(!a)return 0;
    while(*a && *a==*b){a++;b++;}
    return *a==*b;
}
/* Detail widgets may present any row that the stock visual registry knows.
 * Its resolver handles missing/disabled rows with the usual static image.
 * Preserve stock small-map and list performance outside a real portrait card. */
static int dynamic_photo(const char *path){
    const char *prefix="image/generalphoto/ew7dyn_";
    while(*prefix && *prefix==*path){prefix++;path++;}
    if(*prefix)return 0;
    if(path[0]=='b'){
        const char *base="base_";
        while(*base && *base==*path){base++;path++;}
        if(*base)return 0;
    }
    if(*path<'0' || *path>'9')return 0;
    do{path++;}while(*path>='0' && *path<='9');
    return same_portrait(path,".png") || same_portrait(path,"@2x.png");
}
int portrait_small147(A sprite,A b,A img){
    (void)b;
    sprite=clean_portrait(sprite);
    if(!sprite)return 0;
    A texture=clean_portrait(*(A*)(sprite+0x18));
    if(!texture)return 0;
    const char *path=string92(texture+0x28);
    if(!path)return 0;
    if(same_portrait(path,"image/generalphoto/ew7dyn_1521.png"))return 1;
    img=clean_portrait(img);
    if(!img || !dynamic_photo(path) || clean_portrait(*(A*)(img+0x1c0))!=sprite)return 0;
    const char *role=string92(img+0xd0);
    if(same_portrait(role,"wardrobe_preview")){
        A panel=clean_portrait(*(A*)(img+0x118));
        return panel && same_portrait(string92(panel+0xd0),"wardrobe_panel");
    }
    if(!same_portrait(role,"img_general"))return 0;
    A fit=clean_portrait(*(A*)(img+0x118));
    return fit && same_portrait(string92(fit+0xd0),"ew6_portrait_fit");
}
