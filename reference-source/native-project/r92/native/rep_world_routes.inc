/* The World dispatcher also serves command-driven scenario starts which have
   never visited the country picker. The public selector checks the actual
   era (including a temporarily suppressed preview) before arming a start. */
__attribute__((used)) P rep_world_selection(P world,U mode,U era){
    P b=ui_base50();
    if(mode==2)((void(*)(U,U))(b+0x4bac050))(era,1);
    return ((P(*)(P,U,U))(b+0x4bac0cc))(world,mode,era);
}

/* Classic Worlds store side membership on their individual corps. Sample the
   actual classic military and political rules while the old World is intact.
   Neutral observers have no military relationship. Two live corps of the same
   polity can represent the same agreement, but neither is a second nation. */
static unsigned char rep_classic_pair(P a,P c,P b){
    unsigned(*combat)(P,P)=(void*)(b+0x20703e0);
    if(combat(a,c)||combat(c,a))return 4;
    unsigned(*relation)(P,P)=(void*)(b+0x20703f0);
    U from=relation(a,c),to=relation(c,a);
    if(from==2||to==2)return 4;
    return from==1&&to==1?2:1;
}

/* Called by the engine after extending the real roster and before it
   publishes relations. A fresh start follows the authored scenario rules.
   A loaded classic game cannot reapply those rules over its played history. */
int rep_classic_relations(P world,P state,P b){
    if(rep_scope(b)->restoring!=world||!world)return -1;
    P manager=ptr(world,0x290),start=ptr(manager,0x28),end=ptr(manager,0x30);
    U n=value(state,24);
    if(!n||n>256||!valid(start)||end<=start||(end-start)%8||end-start>256*8)return 0;
    unsigned short slots[REP_LIMIT]={0},byCorps[256]={0};
    unsigned char priority[256]={0},weight[256]={0};
    P corps[256]={0};
    U count=(U)((end-start)/8);
    for(U i=0;i<n;i++){
        U id=value(state+0x24+28*i,0);
        if(!rep_country_id(id)||slots[id])return 0;
        slots[id]=(unsigned short)(i+1);
    }
    int(*eligible)(P,U,P,P)=(void*)(b+0x2042ae0);
    for(U i=0;i<count;i++){
        P c=ptr(start,8*i);if(!valid(c))return 0;
        U cid=value(ptr(c,8),0);if(!rep_country_id(cid)||!slots[cid])continue;
        int available=eligible(c,0,0,0);if(available<0)return 0;
        U slot=slots[cid]-1;
        corps[i]=c;byCorps[i]=(unsigned short)slot;
        weight[i]=available?2:1;if(weight[i]>priority[slot])priority[slot]=weight[i];
    }
    /* The core stores one bilateral grade per polity. Work one row at a
       time; migration uses <6 KiB on the game thread even in the 128-corps
       Heroes scenario. The original World/country records are read-only. */
    for(U i=0;i<n;i++){
        if(!priority[i])continue;
        P row=state+0x24+28*i;
        *(U*)(row+4)=value(row,0);
        unsigned char relations[256]={0};
        for(U a=0;a<count;a++){
            if(!corps[a]||byCorps[a]!=i||weight[a]!=priority[i])continue;
            for(U c=0;c<count;c++){
                U j=byCorps[c];
                if(!corps[c]||j>=i||weight[c]!=priority[j])continue;
                relations[j]|=rep_classic_pair(corps[a],corps[c],b);
            }
        }
        for(U j=0;j<i;j++){
            if(!relations[j])continue;
            P pair=state+0x1c24+32*(i*(i-1)/2+j);
            if(value(pair,28)!=1)continue;
            /* Only mutual, uncontested allegiance signs a national alliance.
               A real ongoing military conflict survives a neutral observer. */
            U status=relations[j],grade=status&4?0:status==2?3:1;
            *(U*)(pair+20)=grade;
            *(int*)pair=grade==3?125:grade==0?-150:0;
            /* A scenario's permanent-alliance flag is legal only on an
               actual alliance. Keeping it over a saved war causes the normal
               archive serializer to reject the entire World. */
            *(U*)(pair+24)&=~(8u|32u);
        }
    }
    return 1;
}

void rep_reload_legacy(P world,P result){
    P b=ui_base50(),shadow=b+0x4bc0000;
    U era=value(world,0x1f8);
    P config=ptr(shadow,0);
    /* The original reader populates this shadow only when it recognized a
       genuine classic body from a supported era. Damaged optional data is
       rejected earlier. Check that this is still the very same active World. */
    int restore=result&&valid(world)&&value(world,0x1f4)==2&&
        !*(unsigned char*)(clean(world)+0x254)&&ptr(b,0x37c3ad0)==clean(world)&&
        valid(ptr(world,8))&&valid(ptr(world,0x290))&&config&&value(shadow,8)==era&&
        value(shadow,12)==1&&!value(config,4)&&!value(config,24)&&
        ((P(*)(U))(b+0x2031e84))(era)==config;
    ((void(*)(void))(b+0x203b2e0))();
    if(!restore)return;
    *(U*)(config+4)=value(shadow,12);*(U*)(config+24)=value(shadow,16);
    *(P*)shadow=0;*(P*)(shadow+8)=0;*(P*)(shadow+16)=0;
    RepScope *scope=rep_scope(b);scope->restoring=world;
    *(P*)(b+0x37c3ad0)=world;
    *(unsigned char*)(b+0x37c3ae0)=1;
    *(U*)(b+0x37c3af0)=1;
    ((void(*)(void))(b+0x203c95c))();
    scope->restoring=0;
    /* Unknown signing dates first count from this saved turn. No grant,
       cost or new-scenario reputation bonus fires during migration. */
    if(value(b,0x37c3af0)==3){rep_migrate_pairs(b+0x39ffa50,b);rep_detach_legacy2934(b+0x39ffa50,b);}
}
