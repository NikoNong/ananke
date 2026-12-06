/* Legacy timed-entry sheets are retired. A sheet restored from an older UI
 * closes through the two original scene-lifetime calls, then returns without
 * the old queue/SceneDiplomacy/SceneCountryAgreement continuation. */
#pragma clang section text=".text147" rodata=".rodata147"
typedef unsigned long P;typedef unsigned U;
extern P ui_base50(void);
static void close_retired177(P kernel,P button,P scene){
 P b=ui_base50();(void)button;if(!kernel||!scene)return;
 ((void(*)(P,U))(b+0x1e669c))(scene,0);
 ((void(*)(P,P))(b+0x1df664))(kernel,scene);
}
__attribute__((used)) void enterwar_bind177(P scene,int slot,const char*name,P cb){
 P b=ui_base50();(void)slot;(void)name;(void)cb;
 void(*bind)(P,int,const char*,P)=(void*)(b+0x1e5ba0);
 bind(scene,0,"btn_ok",(P)close_retired177);
 bind(scene,0,"btn_enterwar_close_all",(P)close_retired177);
}
