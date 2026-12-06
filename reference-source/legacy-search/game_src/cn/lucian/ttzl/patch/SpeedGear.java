package cn.lucian.ttzl.patch;
import android.app.*;
import android.os.*;
import android.util.AtomicFile;
import java.io.*;
import java.util.WeakHashMap;

/** Engine polling only. Visible controls belong to the game's own scenes. */
public final class SpeedGear implements Application.ActivityLifecycleCallbacks {
    private final WeakHashMap<Activity,Control> controls=new WeakHashMap<>();
    private static void write(android.content.Context a,String name,String text){AtomicFile f=new AtomicFile(new File(a.getFilesDir(),name));FileOutputStream out=null;try{out=f.startWrite();out.write(text.getBytes("UTF-8"));f.finishWrite(out);}catch(IOException e){if(out!=null)f.failWrite(out);}}
    private static void record(Activity a,String name,String text){android.content.Context c=a.getApplicationContext();RuntimeIo52.submit(name,()->write(c,name,text));}
    private final class Control implements Runnable {
        final Activity a;final boolean baseline;final Handler handler=new Handler(Looper.getMainLooper());
        int selected,token,writtenToken=Integer.MIN_VALUE,commandSeq,rateSeq;boolean running,wroteConfirmed;long frames=-1,lastSync=Long.MIN_VALUE,lastSyncDetail=Long.MIN_VALUE;
        Control(Activity a){this.a=a;baseline=BuildMode.baseline(a);int[] c=GameControls50.command();if(c!=null)commandSeq=c[0];}
        void resume(){selected=GameSpeed50.read(a);token=0;writtenToken=Integer.MIN_VALUE;running=true;handler.removeCallbacks(this);run();}
        void pause(){running=false;handler.removeCallbacks(this);GeneralSearchUi.hide(a);GeneralRecommendation50.hide(a);CountryRecommendation52.hide(a);}
        public void run(){
            if(!running||a.isFinishing()||a.isDestroyed())return;
            if(!baseline){
                WorkshopFiles.connect(a);
                long rate=GameControls50.rate();int seq=(int)(rate>>>32),percent=(int)rate;
                if(seq!=0&&seq!=rateSeq){for(int i=0;i<GameSpeed50.RATES.length;i++)if(GameSpeed50.RATES[i]==percent){selected=i;GameSpeed50.remember(i);token=0;rateSeq=seq;final int index=i;android.content.Context context=a.getApplicationContext();RuntimeIo52.submit("speed",()->{try{GameSpeed50.save(context,index);}catch(IOException e){write(context,"junlue-speed-save.txt",e.toString());}});break;}}
                if(token==0)token=SpeedBridge.apply(GameSpeed50.RATES[selected]);frames=SpeedBridge.frames();long s=SpeedBridge.status();boolean ack=token>0&&(int)(s>>>32)==token&&(int)s==GameSpeed50.RATES[selected];
                if(writtenToken!=token||wroteConfirmed!=ack){writtenToken=token;wroteConfirmed=ack;record(a,"junlue-speed-state.txt","速度读取记录\n时间："+new java.util.Date()+"\n选择："+GameSpeed50.LABELS[selected]+"\n请求编号："+token+"\n引擎确认："+ack+"\n主帧："+frames+"\n独立动画时钟读取："+SpeedBridge.clocks()+"\n连接信息："+SpeedBridge.error()+"\n");}
                long sync=SpeedBridge.syncStatus(),detail=SpeedBridge.syncDetail();
                if(sync!=lastSync||detail!=lastSyncDetail){lastSync=sync;lastSyncDetail=detail;android.content.Context context=a.getApplicationContext();RuntimeIo52.submit("refit",()->write(context,"junlue-refit-state.txt","整军状态\n批次："+(sync>>>32)+"\n已同步："+(sync&65535)+"\n跳过："+((sync>>>16)&65535)+"\n状态："+(detail>>>32)+"\n失败："+(detail&0xffffffffL)+"\n\n"+RefitStatus.message(context)));}
            }
            int[] c=GameControls50.command();if(c!=null&&c[0]!=commandSeq){commandSeq=c[0];GameControls50.open(a,c);}
            GameControls50.pollCountry(a);
            if(running)handler.postDelayed(this,250);
        }
    }
    public void onActivityResumed(Activity a){if(("com.easytech.android.ew6w.EW6Activity".equals(a.getClass().getName())||a instanceof PublicGameActivity61)){Control c=controls.get(a);if(c==null){c=new Control(a);controls.put(a,c);}c.resume();PeopleMigration74.showFailure(a);}}
    public void onActivityPaused(Activity a){Control c=controls.get(a);if(c!=null)c.pause();}
    public void onActivityDestroyed(Activity a){GamePopup64.destroy(a);Control c=controls.remove(a);if(c!=null)c.pause();}
    public void onActivityCreated(Activity a,Bundle b){if(a instanceof PublicGameActivity61)TextGuard61.protect(a.getWindow().getDecorView());}
    public void onActivityStarted(Activity a){}
    public void onActivityStopped(Activity a){}
    public void onActivitySaveInstanceState(Activity a,Bundle b){}
}
