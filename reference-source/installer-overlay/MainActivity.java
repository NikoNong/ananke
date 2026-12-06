package cn.lucian.ttzl.workbench;
import android.app.*;import android.provider.DocumentsContract;import android.util.Log;import android.os.DeadObjectException;import android.os.*;import android.content.*;import android.content.pm.*;import android.net.Uri;import android.provider.Settings;import android.graphics.Color;import android.graphics.Typeface;import android.graphics.drawable.GradientDrawable;import android.view.*;import android.widget.*;
import java.io.*;import java.util.*;import java.util.concurrent.*;import java.util.concurrent.atomic.AtomicBoolean;import java.security.*;import java.lang.ref.WeakReference;
public final class MainActivity extends Activity {
 static final ExecutorService WORK=Executors.newSingleThreadExecutor();static final AtomicBoolean BUSY=new AtomicBoolean();
 static final Handler MAIN=new Handler(Looper.getMainLooper());
 static volatile WeakReference<MainActivity> CURRENT=new WeakReference<>(null);
 static volatile String taskMessage;static volatile int taskProgress=-1;
 interface UiWork{void run(MainActivity activity);}
 static void currentUi(UiWork action){MAIN.post(()->{MainActivity a=CURRENT.get();if(a!=null&&!a.isDestroyed())try{action.run(a);}catch(Exception e){a.message(a.error(e));}});}
 static final String OLD_GAME="com.easytech.androidttzldomesday.ew6m3";
 static final String ORIGINAL="com.easytech.androidttzldomesday.ew6w3",BRIDGE=Core80.GAME+".savebridge94",ORIGINAL_FILES="primary:Android/data/"+ORIGINAL+"/files";
 static final int BRIDGE_VERSION=1004038;
 static final int PICK_APK=10,SAVE_APK=11,PICK_KEY=12,PICK_PASSWORD=13,SAVE_PASSWORD=14,SAVE_KEY=15,ALLOW_INSTALL=18;
 // r94-r97 save transfer: Crownless saves go through the game's SaveBridge94 provider (or its
 // SaveBridgeActivity97 fallback); the original game is only reached through files the player picks.
 static final int IMPORT_GAME=20,EXPORT_GAME=21,PICK_FOR_ORIGINAL=22,ORIGINAL_TREE=23,ORIGINAL_REFERENCE=24,SAVE_FOR_ORIGINAL=25,SAVE_ORIGINAL_COPY=26,BRIDGE_ACTIVITY=27;
 static final String BLOCKED="手机系统拦住了，Installer 叫不动 Crownless（游戏不用开着）。请在手机设置里允许 Crownless「关联启动」，再试一次：\n· 荣耀/华为：设置 → 应用和服务 → 应用启动管理 → Crownless → 改为手动管理，打开「关联启动」（「允许自启动」「允许后台活动」也一起打开）\n· 小米/红米：设置 → 应用设置 → 应用管理 → Crownless → 自启动 打开，省电策略选「无限制」\n· OPPO/一加/realme、vivo/iQOO：应用管理 → Crownless → 允许自启动 / 关联启动\n· 三星：设置 → 电池 → 后台使用限制，把 Crownless 移出「深度睡眠应用」\n还不行的话，可以在游戏内的「存档管理」导入或导出。";
 static final String NO_ORIGINAL_EXPORT="原版 Purgatory 文件夹里还没有导出的存档。请先在原版 本地存档 → 存档管理 → 导出 一次，再回来试。什么都没改。";
 static final String EXPORT_CROWNLESS="ew6_savegame_Crownless.zip",EXPORT_PURGATORY="ew6_savegame_Purgatory.zip";
 ToolUi81 ui;byte[] keyImport,keyExport,passwordExport,pendingSave,convertedSave;boolean treeExports;
 static final int SAVE_DIAGNOSTIC=19, RESTORE_GAME_APK=28;
 volatile boolean gameReady;
 Uri conversionSource,conversionBase;
 File output(){return new File(getFilesDir(),"generated80");}File game(){return new File(output(),IndependentBuild114.FILE_NAME);}File identity(){return new File(getFilesDir(),"identity");}
 public void onCreate(Bundle state){super.onCreate(state);getWindow().setStatusBarColor(0xff381d16);getWindow().setNavigationBarColor(0xffffffff);
  ui=new ToolUi81(this,this::action);setContentView(ui.root);if(state!=null)ui.select(state.getBoolean("backupTab"));CURRENT=new WeakReference<>(this);syncTaskUi();refreshReady();
  WORK.execute(()->{try{InstallSessions.reconcile(getApplicationContext());}catch(Exception e){message(error(e));}});
 }
 @Override protected void onResume(){
  super.onResume();
  if(ui==null)return;
  CURRENT=new WeakReference<>(this);syncTaskUi();refreshReady();
  try {ui.contentUpdate.setVisibility(ContentUpdate107.read(this).needed(installed(Core80.GAME))?android.view.View.VISIBLE:android.view.View.GONE);}
  catch(Exception e){ui.contentUpdate.setVisibility(android.view.View.GONE);}
  android.content.SharedPreferences s=ContentUpdate107.state(this);
  String result=s.getString("result",null);
  if(result!=null){message(result);s.edit().remove("result").apply();}
  android.content.SharedPreferences installState=GameInstallSet.state(this);
  String gameInstallResult=installState.getString("result",null);
  if(gameInstallResult!=null){message(gameInstallResult);installState.edit().remove("result").apply();}
  android.content.SharedPreferences diagnostic=DiagnosticsUpdate131.state(this);
  String diagnosticResult=diagnostic.getString("result",null);
  if(diagnosticResult!=null){message(diagnosticResult);diagnostic.edit().remove("result").apply();}
  InstallSessions.resumed(this);
 }
 @Override protected void onPause(){InstallSessions.paused(this);super.onPause();}
 @Override protected void onDestroy(){if(CURRENT.get()==this)CURRENT=new WeakReference<>(null);super.onDestroy();}
 void syncTaskUi(){setBusy(BUSY.get());if(taskProgress>=0)ui.progress(taskMessage==null?"":taskMessage,taskProgress);if(taskMessage!=null)ui.message(taskMessage);}
 // Picker workflows keep transient data in their owner. If it was recreated, ask
 // the player to restart the workflow instead of launching with missing bytes.
 void ownerUi(Runnable action){MAIN.post(()->{if(CURRENT.get()!=this||isDestroyed()){message("界面已重新打开，请重新选择文件继续。");return;}try{action.run();}catch(Exception e){message(error(e));}});}
 void updateContent(){
  if(!getPackageManager().canRequestPackageInstalls()){
   startActivityForResult(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+getPackageName())),107);
   return;
  }
  task(()->{ContentUpdate107 bundle=ContentUpdate107.read(this);
    PackageInfo game=installed(Core80.GAME);
    if(!bundle.matches(game))throw new IOException("此内容包与已安装的 Crownless 版本不匹配");
    if(!bundle.needed(game)){message("游戏内容已是当前版本");return;}
    bundle.install(this,SigningIdentity.open(identity(),false));
  });
 }
 protected void onSaveInstanceState(Bundle state){state.putBoolean("backupTab",ui.backupSelected);super.onSaveInstanceState(state);}
 void action(String name){if(BUSY.get())return;try{
  if(name.equals("build"))pick(PICK_APK,"*/*");else if(name.equals("install"))install();
  else if(name.equals("save")){
   if(currentGame())task(()->{
    GameInstallSet.requireCurrent(this,game());
    boolean paired=IndependentBuild114.splitFor(game())!=null;
    currentUi(a->a.create(SAVE_APK,paired?"application/zip":"application/vnd.android.package-archive",paired?GameInstallSet.EXPORT_NAME:IndependentBuild114.FILE_NAME));
   });
  }else if(name.equals("restoreGameApk"))pick(RESTORE_GAME_APK,"*/*");
  else if(name.equals("launch")){Intent i=getPackageManager().getLaunchIntentForPackage(Core80.GAME);if(i==null)message("请先生成并安装 Crownless");else startActivity(i);}
  else if(name.equals("contentUpdate"))updateContent();
  else if(name.equals("diagnostics"))diagnostics();
  else if(name.equals("importGame"))chooseGame("导入到哪个游戏",true);else if(name.equals("exportGame"))chooseGame("从哪个游戏导出",false);
  else if(name.equals("restoreGame")){if(bridgeReady())new AlertDialog.Builder(this).setTitle("恢复导入前的存档").setMessage("会先关掉游戏，把现在的存档备份一份，再换回最近一次导入前的存档。").setPositiveButton("恢复",(d,w)->task(()->bridge("restore",null,0,()->call("restore")))).setNegativeButton("取消",null).show();}
  else if(name.equals("backupKey"))backupKey();else if(name.equals("restoreKey"))pick(PICK_KEY,"*/*");
 }catch(Exception e){message(error(e));}}
 void diagnostics(){if(BuildReports81.failure(this).isFile()||installed(Core80.GAME)==null){create(SAVE_DIAGNOSTIC,"application/zip","Purgatory-Crownless_运行诊断_"+new java.text.SimpleDateFormat("yyyyMMdd_HHmmss",Locale.ROOT).format(new Date())+".zip");return;}
  PackageInfo current=installed(Core80.GAME);
  if(DiagnosticsUpdate131.supported(current)){
   if(DiagnosticsUpdate131.installed(current)){try{startActivity(DiagnosticsUpdate131.exportIntent());}catch(Exception e){message(error(e));}return;}
   if(!getPackageManager().canRequestPackageInstalls()){
    startActivityForResult(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+getPackageName())),131);return;
   }
   task(()->{message("正在更新诊断入口");DiagnosticsUpdate131.install(this,SigningIdentity.open(identity(),false));});return;
  }
  try{startActivity(new Intent().setComponent(new ComponentName(Core80.GAME,"cn.purgatory.undying.DiagnosticsActivity80")));}catch(Exception e){message("打不开 Crownless 的诊断，请重新安装 Crownless");}
 }
 void refreshReady(){
  if(BUSY.get()){ui.ready(false);return;}
  WORK.execute(()->{
   boolean ready=GeneratedGameCache.ready(this,game());
   currentUi(a->{if(!BUSY.get()){a.gameReady=ready;a.ui.ready(ready);InstallSessions.decorate(a);}});
  });
 }
 void setBusy(boolean b){ui.busy(b);if(b)getWindow().addFlags(128);else getWindow().clearFlags(128);}
 void message(String s){taskMessage=s;currentUi(a->a.ui.message(s));}String error(Throwable e){return BuildReports81.player(this,e);}
 void progress(String text,int percent){taskMessage=text;taskProgress=percent;currentUi(a->a.ui.progress(text,percent));}
 interface Task{void run()throws Exception;}
 void task(Task job){if(!BUSY.compareAndSet(false,true))return;setBusy(true);WORK.execute(()->{try{job.run();}catch(Exception e){message(error(e));}finally{BUSY.set(false);currentUi(a->{a.setBusy(BUSY.get());a.refreshReady();});}});}
 void pick(int request,String mime){startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).setType(mime).addCategory(Intent.CATEGORY_OPENABLE),request);}
 void create(int request,String mime,String name){startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT).setType(mime).addCategory(Intent.CATEGORY_OPENABLE).putExtra(Intent.EXTRA_TITLE,name),request);}
 PackageInfo installed(String pkg){try{return getPackageManager().getPackageInfo(pkg,Build.VERSION.SDK_INT>=28?PackageManager.GET_SIGNING_CERTIFICATES:PackageManager.GET_SIGNATURES);}catch(PackageManager.NameNotFoundException e){return null;}}
 void checkCertificate(byte[] cert)throws Exception{for(String pkg:new String[]{Core80.GAME,OLD_GAME}){PackageInfo p=installed(pkg);if(p==null)continue;android.content.pm.Signature[] signatures=Build.VERSION.SDK_INT>=28?(p.signingInfo==null?null:p.signingInfo.getApkContentsSigners()):p.signatures;if(signatures==null||signatures.length!=1||!Arrays.equals(signatures[0].toByteArray(),cert))throw new IOException("签名对不上。请先点「恢复更新签名」，用原来的备份");}}
 SigningIdentity loadIdentity()throws Exception{SigningIdentity id=SigningIdentity.open(identity(),installed(Core80.GAME)==null&&installed(OLD_GAME)==null);checkCertificate(id.certificate.getEncoded());return id;}
 boolean currentGame(){
  if(gameReady)return true;
  ui.ready(false);message("请先用这版 Installer 重新生成游戏");return false;
 }
 // Only completed writes advance the copy phase; the full source SHA check remains in assemble().
 static final class OriginalCopyProgress {
  static final long INTERVAL_NANOS=250000000L;
  final long total;final Core80.Progress callback;long copied,lastReportNanos;
  OriginalCopyProgress(long total,Core80.Progress callback,long now){this.total=total;this.callback=callback;report(now);}
  int percent(){return 3+(int)(copied*8L/total);}
  void report(long now){
   lastReportNanos=now;
   callback.set(String.format(Locale.ROOT,"正在复制原版安装包：%.1f / %.1f MB",copied/(1024d*1024d),total/(1024d*1024d)),percent());
  }
  void wrote(int count,long now){
   if(count==0)return;
   copied+=count;
   if(copied==total||now-lastReportNanos>=INTERVAL_NANOS)report(now);
  }
  void syncing(){callback.set("正在保存已复制的原版安装包…",percent());}
 }
 static void copyOriginal(InputStream in,FileOutputStream out,OriginalCopyProgress copy)throws IOException{
  byte[] buffer=new byte[1024*1024];
  for(int n;(n=in.read(buffer))!=-1;){
   if(n>copy.total-copy.copied)throw new IOException(BuildSpec92.SOURCE_ERROR);
   out.write(buffer,0,n);
   copy.wrote(n,System.nanoTime());
  }
  copy.syncing();
  out.getFD().sync();
 }
 void generate(Uri uri)throws Exception{
  try{
  gameReady=false;
  currentUi(a->{a.gameReady=false;a.ui.ready(false);});
  SigningIdentity id=loadIdentity();PackageInfo installed=installed(Core80.GAME);if(installed!=null&&(Build.VERSION.SDK_INT>=28?installed.getLongVersionCode():installed.versionCode)>Core80.VERSION)throw new IOException("手机上的 Crownless 比这个 Installer 新，请装新版 Installer");
  output().mkdirs();GameInstallSet.clearInterrupted(output());IndependentBuild114.clearInterrupted(output());if(new StatFs(output().getPath()).getAvailableBytes()<BuildSpec92.REQUIRED_FREE_BYTES)throw new IOException(BuildSpec92.SPACE_ERROR);
  progress("检查签名",2);
  SigningPreflight81.check(new File(getApplicationInfo().sourceDir),new File(output(),"signing-check.apk"),id);
  File copy=new File(output(),"selected-original.tmp");try{
   OriginalCopyProgress copying=new OriginalCopyProgress(Core80.SOURCE_SIZE,this::progress,System.nanoTime());
   try(InputStream in=getContentResolver().openInputStream(uri);FileOutputStream out=new FileOutputStream(copy)){if(in==null)throw new IOException("读不了这个原包，换一个试试");copyOriginal(in,out,copying);}
   File built=IndependentBuild114.build(copy,output(),new File(getApplicationInfo().sourceDir),id.key,id.certificate,(text,pct)->{
    if(pct<100)progress(text,pct);
   });
   id.recordVersion(Core80.VERSION);
   BuildReports81.clear(this);
   try(GenerationProgress2937 finishing=new GenerationProgress2937(this::progress)){
    finishing.set("保存生成记录",99);
    GeneratedGameCache.activate(this,built);GameInstallSet.cleanupAfterBuild(built);
   }
   progress("生成完成",100);
  }finally{copy.delete();}
  }catch(Exception e){BuildReports81.record(this,e);throw e;}
 }
 void install(){if(InstallSessions.hasPending(this)){task(()->InstallSessions.resumeExisting(this));return;}if(!currentGame())return;if(!getPackageManager().canRequestPackageInstalls()){startActivityForResult(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+getPackageName())),ALLOW_INSTALL);return;}
  progress("正在检查安装包…",0);
  task(()->{
   File base=game();
   GameInstallSet.requireCurrent(this,base);
   File split=IndependentBuild114.splitFor(base);
   if(split!=null){GameInstallSet.install(this,base,split);return;}
   currentUi(a->{a.progress("正在打开系统安装确认…",100);Intent i=new Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse("content://"+a.getPackageName()+".apk80/game.apk"),"application/vnd.android.package-archive").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);a.startActivity(i);});
  });
 }
 void export(Uri uri,File source)throws Exception{try(InputStream in=new FileInputStream(source);OutputStream out=getContentResolver().openOutputStream(uri,"wt")){if(out==null)throw new IOException("存不了文件，换个位置试试");byte[] b=new byte[1024*1024];for(int n;(n=in.read(b))!=-1;)out.write(b,0,n);}message("已保存");}
 void export(Uri uri,byte[] data)throws Exception{if(data==null)throw new IOException("待保存的数据已失效，请重新完成刚才的操作。保存位置没有改动。");try(OutputStream out=getContentResolver().openOutputStream(uri,"wt")){if(out==null)throw new IOException("存不了文件，换个位置试试");out.write(data);out.flush();}}
 void backupKey(){task(()->{byte[] random=new byte[32];new SecureRandom().nextBytes(random);char[] pw=java.util.Base64.getUrlEncoder().withoutPadding().encodeToString(random).toCharArray();try{keyExport=loadIdentity().backup(pw);passwordExport=new String(pw).getBytes("UTF-8");ownerUi(()->create(SAVE_PASSWORD,"text/plain","Crownless_更新签名密码.txt"));}finally{Arrays.fill(pw,'\0');Arrays.fill(random,(byte)0);}});}
 // ---- r94-r97 save transfer ----
 static Uri bridgeUri(String path){return Uri.parse("content://"+BRIDGE+"/"+path);}
 static final class BridgeSilent extends IOException{BridgeSilent(){super("Crownless 没反应，请再试一次");}}
 interface BridgeCall{String run()throws Exception;}
 /** Provider first; retried while the game's bridge process is starting. Returns null when the provider stays unreachable. */
 static String retry(BridgeCall call)throws Exception{Exception last=null;for(int attempt=0;attempt<3;){try{return call.run();}catch(Exception e){last=e;if(!unreachable(e))throw e;attempt++;Thread.sleep(attempt*700L);}}Log.w("Crownless","save provider unreachable, using activity",last);return null;}
 static boolean unreachable(Throwable e){for(Throwable t=e;t!=null;t=t.getCause()){String m=t.getMessage()==null?"":t.getMessage();if(t instanceof DeadObjectException||(t instanceof FileNotFoundException&&m.contains("No content provider"))||(t instanceof IllegalArgumentException&&(m.contains("Unknown authority")||m.contains("Unknown URI")||m.contains("No content provider")))||t instanceof BridgeSilent)return true;}return false;}
 /** Runs a bridge operation; when the provider can't be reached, falls back to the transparent SaveBridgeActivity97 (Android 8-15 association-start chain). */
 void bridge(String op,Uri uri,int grant,BridgeCall call)throws Exception{String r=retry(call);if(r!=null)message(r);else currentUi(a->a.bridgeActivity(op,uri,grant));}
 void bridgeActivity(String op,Uri uri,int grant){try{Intent i=new Intent().setClassName(Core80.GAME,"cn.purgatory.undying.SaveBridgeActivity97").putExtra("op",op);if(uri!=null){i.setData(uri);i.addFlags(grant);}startActivityForResult(i,BRIDGE_ACTIVITY);ui.message("正在让 Crownless 处理…");}catch(Exception e){ui.message(BLOCKED);}}
 /** r101: the game's admit() refuses with an English SecurityException ("Crownless save channel: caller not allowed"); the player sees this instead, the English goes to Log and the diagnostics. */
 /** r101: SaveBridgeActivity97.run() refuses an unofficial Installer with this (game-side, unchanged) text. */
 static final String ACTIVITY_DENIED="只有 Crownless Installer 能用这个功能";
 static final String CHANNEL_DENIED="无法访问游戏存档，存档没有动：如果这个 Installer 不是官方版，请卸载后重新安装官方版 Crownless Installer（卸载 Installer 不会丢游戏存档）；如果手机上的游戏不是这个 Installer 生成的，请先打开游戏 → 本地存档 → 存档管理 → 导出，把 Android/data/"+Core80.GAME+"/files/ew6_savegame.zip 另存到手机别处，再在「生成游戏」页重新生成并安装，装好后在「存档管理」页点「导入游戏存档」选那份 zip。";
 IOException denied(SecurityException e){Log.w("Crownless","save channel refused: "+e.getMessage(),e);BuildReports81.recordChannel(this,e);return new IOException(CHANNEL_DENIED,e);}
 OutputStream bridgeOut(String path)throws IOException{try{return getContentResolver().openOutputStream(bridgeUri(path),"wt");}catch(SecurityException e){throw denied(e);}}
 InputStream bridgeIn(String path)throws IOException{try{return getContentResolver().openInputStream(bridgeUri(path));}catch(SecurityException e){throw denied(e);}}
 String call(String method)throws Exception{Bundle b;try{b=getContentResolver().call(bridgeUri(""),method,null,null);}catch(SecurityException e){throw denied(e);}if(b==null)throw new BridgeSilent();String text=b.getString("message","");if(b.getBoolean("ok"))return text;throw new IOException(text);}
 boolean bridgeReady(){PackageInfo p;try{p=getPackageManager().getPackageInfo(Core80.GAME,PackageManager.GET_PROVIDERS);}catch(PackageManager.NameNotFoundException e){p=null;}String problem=null;
  if(p==null)problem="还没装 Crownless，请先在「生成游戏」里生成并安装。";
  else{boolean provider=false;if(p.providers!=null)for(android.content.pm.ProviderInfo info:p.providers)if(info!=null&&BRIDGE.equals(info.authority))provider=true;
   if((Build.VERSION.SDK_INT>=28?p.getLongVersionCode():p.versionCode)<BRIDGE_VERSION)problem="当前 Crownless 版本过旧，请先在「生成游戏」里重新生成并安装（覆盖安装，存档不会丢）。";
   else if(!provider)problem="这个 Crownless 太旧，导不了存档。请先在「生成游戏」里重新生成并安装（覆盖安装，存档不会丢）。";}
  if(problem==null)return true;message(problem);return false;}
 String missingGame(String pkg,boolean importing){if(pkg.equals(ORIGINAL))return importing?"还没装原版 Purgatory，无法把进度导回去。请先安装原版后再试。":"还没装原版 Purgatory，无法导出它的存档。请先安装原版后再试。";return importing?"还没装 Crownless，无法导入存档。请先在「生成游戏」里生成并安装。":"还没装 Crownless，无法导出它的存档。请先在「生成游戏」里生成并安装。";}
 void showMissing(String pkg,boolean importing){new AlertDialog.Builder(this).setTitle(pkg.equals(ORIGINAL)?"还没装原版 Purgatory":"还没装 Crownless").setMessage(missingGame(pkg,importing)).setPositiveButton("确定",null).show();}
 void chooseGame(String title,boolean importing){final String[] pkgs={Core80.GAME,ORIGINAL};String[] names={"Crownless",importing?"导回原版（只同步进度）":"原版 Purgatory"};
  new AlertDialog.Builder(this).setTitle(title).setItems(names,(d,w)->{if(installed(pkgs[w])==null){showMissing(pkgs[w],importing);return;}target(pkgs[w],importing);}).setNegativeButton("取消",null).show();}
 void target(String pkg,boolean importing){
  if(!pkg.equals(Core80.GAME)){if(importing){pendingSave=null;convertedSave=null;conversionSource=null;conversionBase=null;pick(PICK_FOR_ORIGINAL,"*/*");return;}
   new AlertDialog.Builder(this).setTitle("从原版 Purgatory 导出").setMessage("原版 Purgatory 不是我们做的游戏，里面没有存档桥接，Installer 不能直接读取它的私有目录。\n\n1. 先打开原版 → 本地存档 → 存档管理 → 导出。存档会放在：\nAndroid/data/"+ORIGINAL+"/files/ew6_savegame.zip\n2. 回到这里点「选择文件夹」，在弹出的文件夹里选中 files，点允许。下一步会另存为 "+EXPORT_PURGATORY+"。\n\n有些手机（Android 14 及以上、荣耀等）不让选这个文件夹。这时请用手机的文件管理把上面那个文件复制到「下载」，自行改名为 "+EXPORT_PURGATORY+" 以免和 Crownless 存档混在一起；再在这页点「导入游戏存档」即可导进 Crownless。").setPositiveButton("选择文件夹",(d,w)->{treeExports=true;openOriginalTree();}).setNegativeButton("关闭",null).show();return;}
  if(bridgeReady()){if(importing)pick(IMPORT_GAME,"*/*");else create(EXPORT_GAME,"application/zip",EXPORT_CROWNLESS);}}
 static boolean sameDocument(Uri a,Uri b){
  if(a==null||b==null)return false;if(a.normalizeScheme().equals(b.normalizeScheme()))return true;
  try{return Objects.equals(a.getAuthority(),b.getAuthority())&&DocumentsContract.getDocumentId(a).equals(DocumentsContract.getDocumentId(b));}catch(Exception ignored){return false;}
 }
 void originalTargetDialog(){new AlertDialog.Builder(this).setTitle("导回原版：只同步关卡进度")
  .setMessage("请再选择一份原版 Purgatory "+BuildSpec92.SOURCE_VERSION+" 刚导出的存档作为底档。\n\n原版的金币、勋章、人物、装备、养成和已有领奖记录都以这份底档为准；只合并原版支持的通关记录与星数。二创关卡、专属内容、进行中的战局及全解锁测试档不会带回。\n\n下一步会显示转换清单，确认后另存兼容存档。你选的两份文件都不会被修改。")
  .setPositiveButton("选择原版存档",(d,w)->pick(ORIGINAL_REFERENCE,"application/zip"))
  .setNegativeButton("取消",(d,w)->pendingSave=null).show();}
 void previewOriginal(OriginalProgress150.Result result){pendingSave=null;
  if(!result.changed){convertedSave=null;message(result.summary);return;}
  convertedSave=result.zip;
  new AlertDialog.Builder(this).setTitle("确认同步到原版的进度").setMessage(result.summary)
   .setPositiveButton("另存兼容存档",(d,w)->create(SAVE_FOR_ORIGINAL,"application/zip",EXPORT_PURGATORY))
   .setNegativeButton("取消",(d,w)->convertedSave=null).show();}
 void openOriginalTree(){Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);i.putExtra(DocumentsContract.EXTRA_INITIAL_URI,DocumentsContract.buildDocumentUri("com.android.externalstorage.documents",ORIGINAL_FILES));try{startActivityForResult(i,ORIGINAL_TREE);}catch(Exception e){message("这台手机不让选文件夹，请改用「保存到下载」。");}}
 static String originalFiles(String id){if(id==null)return null;if(id.equals("primary:Android/data/"+ORIGINAL))return ORIGINAL_FILES;if(id.equals(ORIGINAL_FILES))return id;return null;}
 byte[] readUri(Uri uri)throws Exception{try(InputStream in=getContentResolver().openInputStream(uri)){if(in==null)throw new FileNotFoundException();return Core80.readAll(in,128*1024*1024);}}
 void importToCrownless(Uri uri)throws Exception{message("正在检查存档…");byte[] b=Core80.readAll(getContentResolver().openInputStream(uri),128*1024*1024);
  if(SaveZip96.isHeadquarters(b))Core80.checkSave(b);
  else{
   if(b.length<4||Core80.le32(b,0)!=0x04034b50L)throw new IOException("认不出这个文件。请选游戏「存档管理」导出的存档（ew6_savegame.zip，或文件名带 Purgatory / Crownless 的 zip 也可以）");
   byte[] hq=SaveZip96.read(b).files.get(SaveZip96.HQ);
   if(hq==null)throw new IOException("这个压缩包里没有存档");Core80.checkSave(hq);
  }
  bridge("import",uri,Intent.FLAG_GRANT_READ_URI_PERMISSION,()->{try(OutputStream out=bridgeOut("incoming")){if(out==null)throw new BridgeSilent();out.write(b);}return call("import");});}
 String exportFromCrownless(Uri uri)throws Exception{try(InputStream in=bridgeIn("export")){if(in==null)throw new BridgeSilent();try(OutputStream out=getContentResolver().openOutputStream(uri,"wt")){if(out==null)throw new IOException("存不到你选的位置，换个地方试试");byte[] buf=new byte[65536];for(int n;(n=in.read(buf))!=-1;)out.write(buf,0,n);}}return "已导出 "+EXPORT_CROWNLESS+"。";}
 void originalTree(Uri tree)throws Exception{try{getContentResolver().takePersistableUriPermission(tree,Intent.FLAG_GRANT_READ_URI_PERMISSION);}catch(Exception ignored){}
  String files=originalFiles(DocumentsContract.getTreeDocumentId(tree));if(files==null)throw new IOException("选的不是原版 Purgatory 的 files 文件夹，什么都没改。请选 Android/data/"+ORIGINAL+"/files。");
  Uri save=DocumentsContract.buildDocumentUriUsingTree(tree,files+"/ew6_savegame.zip");byte[] current;SaveZip96.Pack pack;
  try{current=readUri(save);pack=SaveZip96.read(current);}catch(FileNotFoundException e){throw new IOException(NO_ORIGINAL_EXPORT);}
  if(treeExports){SaveZip96.checkHq(pack.files.get(SaveZip96.HQ));convertedSave=current;ownerUi(()->create(SAVE_ORIGINAL_COPY,"application/zip",EXPORT_PURGATORY));return;}
  if(pendingSave==null)throw new IOException("请先选择要导回原版的 Crownless 存档");
  OriginalProgress150.Result result=OriginalProgress150.convert(pendingSave,current);
  ownerUi(()->previewOriginal(result));}
 protected void onActivityResult(int req,int result,Intent intent){super.onActivityResult(req,result,intent);
  if(req==131){if(getPackageManager().canRequestPackageInstalls())diagnostics();return;}
  if(req==107){if(getPackageManager().canRequestPackageInstalls())updateContent();return;}
  if(req==BRIDGE_ACTIVITY){if(intent==null||!intent.hasExtra("ok")){message(BLOCKED);return;}String text=intent.getStringExtra("message");if(intent.getBooleanExtra("ok",false)&&"OK".equals(text))text="已导出 "+EXPORT_CROWNLESS+"。";if(!intent.getBooleanExtra("ok",false)&&text!=null&&text.contains(ACTIVITY_DENIED)){denied(new SecurityException("SaveBridgeActivity97: "+text));message(CHANNEL_DENIED);return;}message(BuildReports81.player(this,text));return;}if(req==ALLOW_INSTALL){if(getPackageManager().canRequestPackageInstalls())install();return;}if(result!=RESULT_OK||intent==null||intent.getData()==null){if(req==SAVE_PASSWORD||req==SAVE_KEY){keyExport=null;passwordExport=null;}if(req==PICK_FOR_ORIGINAL||req==ORIGINAL_REFERENCE||req==SAVE_FOR_ORIGINAL){pendingSave=null;convertedSave=null;conversionSource=null;conversionBase=null;}return;}Uri uri=intent.getData();
  if(req==SAVE_DIAGNOSTIC)task(()->{OutputStream out=getContentResolver().openOutputStream(uri,"wt");if(out==null)throw new IOException("诊断没存上，换个位置试试");BuildReports81.export(this,out);message("诊断已保存");});
  else if(req==PICK_APK)task(()->generate(uri));else if(req==SAVE_APK)task(()->GameInstallSet.export(this,uri,game()));
  else if(req==RESTORE_GAME_APK)task(()->GameInstallSet.restore(this,uri,game()));
  else if(req==IMPORT_GAME)task(()->importToCrownless(uri));
  else if(req==EXPORT_GAME)task(()->bridge("export",uri,Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_WRITE_URI_PERMISSION,()->exportFromCrownless(uri)));
  else if(req==PICK_FOR_ORIGINAL)task(()->{byte[] b=readUri(uri);SaveZip96.checkHq(SaveZip96.read(b).files.get(SaveZip96.HQ));conversionSource=uri;pendingSave=b;ownerUi(this::originalTargetDialog);});
  else if(req==ORIGINAL_TREE)task(()->originalTree(uri));
  else if(req==ORIGINAL_REFERENCE)task(()->{if(pendingSave==null)throw new IOException("请重新选择 Crownless 存档");OriginalProgress150.Result r=OriginalProgress150.convert(pendingSave,readUri(uri));conversionBase=uri;ownerUi(()->previewOriginal(r));});
  else if(req==SAVE_FOR_ORIGINAL)task(()->{if(convertedSave==null)throw new IOException("请重新完成兼容转换");if(sameDocument(uri,conversionSource)||sameDocument(uri,conversionBase))throw new IOException("请另存为新文件，不要覆盖选入的存档");export(uri,convertedSave);convertedSave=null;message("兼容存档已另存为 "+EXPORT_PURGATORY+"，所选的原版底档与 Crownless 存档都没有改动。\n导回原版时，请把这个文件放到 Android/data/"+ORIGINAL+"/files/ew6_savegame.zip（原版「存档管理」只认这个文件名，可先改名），再打开原版「存档管理」导入。替换同名文件前请先留一份备份。\n如果原版在选择底档后又有新进度，请先重新导出原版存档，再进行转换。");});
  else if(req==SAVE_ORIGINAL_COPY)task(()->{export(uri,convertedSave);convertedSave=null;message("原版 Purgatory 的存档已另存为 "+EXPORT_PURGATORY+"，可以在这页导入到 Crownless。");});
  else if(req==PICK_KEY)task(()->{keyImport=Core80.readAll(getContentResolver().openInputStream(uri),16384);ownerUi(()->{message("再选签名备份的密码文件");pick(PICK_PASSWORD,"text/plain");});});
  else if(req==PICK_PASSWORD)task(()->{if(keyImport==null)throw new IOException("签名备份选择已失效，请重新选择签名备份和密码文件。更新签名没有改动。");byte[] pwbytes=Core80.readAll(getContentResolver().openInputStream(uri),4096);String text=new String(pwbytes,"UTF-8");if(text.startsWith("\ufeff"))text=text.substring(1);if(text.endsWith("\r\n"))text=text.substring(0,text.length()-2);else if(text.endsWith("\n"))text=text.substring(0,text.length()-1);if(text.indexOf('\n')>=0||text.indexOf('\r')>=0||text.length()<8||text.length()>1024)throw new IOException("这不是签名备份的密码文件");char[] password=text.toCharArray();try{SigningIdentity.Restored r=SigningIdentity.decodeBackup(keyImport,password);checkCertificate(r.cert.getEncoded());SigningIdentity.installBackup(identity(),r);GeneratedGameCache.invalidate(this);currentUi(a->{a.gameReady=false;a.ui.ready(false);});message("更新签名已恢复，请重新生成或恢复对应的游戏安装包");}finally{Arrays.fill(password,'\0');Arrays.fill(pwbytes,(byte)0);keyImport=null;}});
  else if(req==SAVE_PASSWORD)task(()->{if(passwordExport==null||keyExport==null)throw new IOException("签名备份数据已失效，请重新点「备份更新签名」。保存位置没有改动。");export(uri,passwordExport);Arrays.fill(passwordExport,(byte)0);passwordExport=null;ownerUi(()->create(SAVE_KEY,"application/octet-stream","Crownless_更新签名备份.ttzlkey"));});
  else if(req==SAVE_KEY)task(()->{if(keyExport==null)throw new IOException("签名备份数据已失效，请重新点「备份更新签名」。保存位置没有改动。");export(uri,keyExport);keyExport=null;message("更新签名已备份");});
 }
}
