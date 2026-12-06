/* Included by music155.c. The JNI layout is the frozen Android JNI ABI.
 * The ecNative/ecMusic fields are from the pinned upstream classes.dex.
 * Use the original Music player, so stock volume/pause/background handling
 * and the decoder's true end position apply, independent of game speed. */
typedef struct {P owner,pollAt;U cue,heard;} BattleMusic2925;
_Static_assert(sizeof(BattleMusic2925)<=128,"remaining shuffle state");
static BattleMusic2925*battle_state2925(P b){return (void*)(b+JL_MUSIC_SHUFFLE2922+384);}
static void cancel_battle2925(P b){battle_state2925(b)->owner=0;}
static P music_now2925(P b){
 long t[2]={0};if(((int(*)(int,long*))(b+0x159520))(1,t)||t[0]<0||t[1]<0||t[1]>=1000000000)return 0;
 return (P)t[0]*1000000000ul+(P)t[1];
}
static void next_battle2925(P b,Pref*s,P owner){
 U cue=music_shuffle2922_pick(b,MUSIC_BATTLE2922,s->livepack==7?s->livecue:0,1);
 char file[20];path(file,7,cue);music_stock155(owner,file,0);
 remember(b,7,cue);s->reserved=cue;
 *battle_state2925(b)=(BattleMusic2925){owner,music_now2925(b)+1000000000ul,cue,0};
}
enum {
 JNI_ExceptionClear2925=17,
 JNI_DeleteLocalRef2925=23,
 JNI_GetObjectClass2925=31,
 JNI_GetMethodID2925=33,
 JNI_CallBooleanMethodA2925=39,
 JNI_CallIntMethodA2925=51,
 JNI_GetFieldID2925=94,
 JNI_GetObjectField2925=95,
 JNI_GetBooleanField2925=96,
 JNI_GetStaticFieldID2925=144,
 JNI_GetStaticObjectField2925=145,
 JNI_ExceptionCheck2925=228,
};
typedef struct {P env,klass,method;} MusicJni2925;
typedef P (*MusicFieldId2925)(P,P,const char*,const char*);
typedef P (*MusicObject2925)(P,P,P);
typedef unsigned char (*MusicBoolean2925)(P,P,P);
static int battle_playback2925(P b){
 MusicJni2925 j={0};
 if(!((int(*)(MusicJni2925*,const char*,const char*,const char*))(b+0x300a00))(
      &j,"com/easytech/lib/ecNative","getBackgroundMusicVolume","()F")||!j.env||!j.klass)return 0;
 P *fn=*(P**)j.env,ec=0,ecClass=0,player=0,playerClass=0;
 int result=0;unsigned char (*exception)(P)=(void*)fn[JNI_ExceptionCheck2925];
 void (*release)(P,P)=(void*)fn[JNI_DeleteLocalRef2925];
 if(exception(j.env)){release(j.env,j.klass);return 0;}
 P id=((MusicFieldId2925)fn[JNI_GetStaticFieldID2925])(j.env,j.klass,"backgroundMusicPlayer","Lcom/easytech/lib/ecMusic;");
 if(!id)goto done;
 ec=((MusicObject2925)fn[JNI_GetStaticObjectField2925])(j.env,j.klass,id);if(!ec)goto done;
 ecClass=((P(*)(P,P))fn[JNI_GetObjectClass2925])(j.env,ec);if(!ecClass)goto done;
 for(U i=0;i<2;i++){
  id=((MusicFieldId2925)fn[JNI_GetFieldID2925])(j.env,ecClass,i?"mManualPaused":"mIsPaused","Z");
  if(!id||((MusicBoolean2925)fn[JNI_GetBooleanField2925])(j.env,ec,id)||exception(j.env))goto done;
 }
 id=((MusicFieldId2925)fn[JNI_GetFieldID2925])(j.env,ecClass,"mBackgroundMediaPlayer","Landroid/media/MediaPlayer;");
 if(!id)goto done;
 player=((MusicObject2925)fn[JNI_GetObjectField2925])(j.env,ec,id);if(!player)goto done;
 playerClass=((P(*)(P,P))fn[JNI_GetObjectClass2925])(j.env,player);if(!playerClass)goto done;
 P playing=((MusicFieldId2925)fn[JNI_GetMethodID2925])(j.env,playerClass,"isPlaying","()Z");if(!playing)goto done;
 if(((unsigned char(*)(P,P,P,const void*))fn[JNI_CallBooleanMethodA2925])(j.env,player,playing,0)){result=1;goto done;}
 if(exception(j.env))goto done;
 P duration=((MusicFieldId2925)fn[JNI_GetMethodID2925])(j.env,playerClass,"getDuration","()I");if(!duration)goto done;
 int total=((int(*)(P,P,P,const void*))fn[JNI_CallIntMethodA2925])(j.env,player,duration,0);
 if(exception(j.env)||total<=0)goto done;
 P position=((MusicFieldId2925)fn[JNI_GetMethodID2925])(j.env,playerClass,"getCurrentPosition","()I");if(!position)goto done;
 int pos=((int(*)(P,P,P,const void*))fn[JNI_CallIntMethodA2925])(j.env,player,position,0);
 /* At end some Android codecs report the last decoded frame's position. */
 if(!exception(j.env)&&pos>=0&&pos>=total-50)result=2;
done:
 if(exception(j.env)){((void(*)(P))fn[JNI_ExceptionClear2925])(j.env);result=0;}
 if(playerClass)release(j.env,playerClass);
 if(player)release(j.env,player);
 if(ecClass)release(j.env,ecClass);
 if(ec)release(j.env,ec);
 release(j.env,j.klass);return result;
}
