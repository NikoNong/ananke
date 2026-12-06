/* The live era configuration governs diplomacy. The selected page context also owns the challenge choice. */
static int diplomacy_context2916(Kb2912*s,A scene,A kernel,A b){
 Ui50*u=(void*)(b+UI50_OFFSET);
 if(!scene||scene!=s->diplomacy_scene2916||!kernel||kernel!=s->diplomacy_kernel2916||
    !s->diplomacy_form2916||u->country_owner52!=scene||
    u->country_epoch52!=s->diplomacy_epoch2916||
    u->country_mode52!=s->diplomacy_era2916||s->selected_era!=s->diplomacy_era2916)return 0;
 return ptr(scene,8)==kernel&&ptr(scene,0x60)==s->diplomacy_form2916&&
        word(scene,0x294)==s->diplomacy_era2916;
}
static int diplomacy_supported2916(U era,A b){
 return ((int(*)(U))(b+0x4bac000))(era)!=0;
}
static void diplomacy_bind2916(A scene,A b){
 Kb2912*s=st(b);Ui50*u=(void*)(b+UI50_OFFSET);
 s->diplomacy_scene2916=scene;s->diplomacy_kernel2916=ptr(scene,8);
 s->diplomacy_form2916=ptr(scene,0x60);s->diplomacy_epoch2916=u->country_epoch52;
 s->diplomacy_era2916=word(scene,0x294);

}
__attribute__((used)) int kb2916_diplomacy_prepare(A scene,U era,U runtime_id,A b){
 Kb2912*s=st(b);A kernel=s->diplomacy_kernel2916;
 if(!diplomacy_context2916(s,scene,kernel,b)||era!=s->diplomacy_era2916||!runtime_id)return 0;
 U enabled=diplomacy_supported2916(era,b);
 U epoch=word(b,0x4bc0040)+1u;if(!epoch)epoch=1;
 /* Mirror only the context checked by the original start wrapper. There is
  * no stock confirmation window here: leave its scene/form pointers empty.
  * 0x2be960 -> 0x4bacf74 validates, queues and clears this context itself. */
 *(A*)(b+0x4bc0020)=0;*(A*)(b+0x4bc0028)=kernel;
 *(A*)(b+0x4bc0030)=0;*(A*)(b+0x4bc0038)=scene;
 *(U*)(b+0x4bc0040)=epoch;*(U*)(b+0x4bc0044)=era;
 *(U*)(b+0x4bc0048)=runtime_id;*(U*)(b+0x4bc004c)=enabled;
 *(U*)(b+0x4bc0050)=1;
 s->challenge_pending2917=s->challenge_choice2917?1u:0u;
 s->challenge_era2917=era;s->challenge_country2917=runtime_id;
 return 1;
}

extern void rep_initial_world(A state,A b);
extern int rep_classic_relations(A world,A state,A b);
extern int rep_history_ready2934(A world,A state,A b);
/* Historical seeding requires the compact new-scenario origin AND a one-use
 * World receipt. A continuing save cannot replay this new-world operation. */
__attribute__((used)) int kb2917_diplomacy_new_world(A world){
 A b=ui_base50();int ready=((int(*)(A))(b+0x203d87c))(world);
 if(!ready||!world||word(world,0x1f4)!=2)return ready;
 A state=b+0x39ffa50;
 int restored=rep_classic_relations(world,state,b);if(restored>=0)return restored;
 if(!rep_history_ready2934(world,state,b))return 0;
 return ready;
}

/* Never settle resources with a defeated or decorative duplicate. When both
 * live corps belong to an AI polity, the upstream wallet has no shared owner.
 * It is safer to decline that ambiguous transaction than debit a random corps. */
__attribute__((used)) A diplomacy_recipient_choice2925(A first,A second,A manager,A b){
 int (*eligible)(A,U,A,A)=(void*)(b+0x2042ae0);
 int left=eligible(first,0,0,0),right=eligible(second,0,0,0);
 if(left<0||right<0||(!left&&!right))return 0;
 if(!left)return second;
 if(!right)return first;
 A player=((A(*)(A))(b+0x1b7578))(manager);
 return player==first||player==second?player:0;
}
