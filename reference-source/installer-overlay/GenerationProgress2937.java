package cn.lucian.ttzl.workbench;

import java.io.*;
import java.security.MessageDigest;
import java.util.*;
import java.util.zip.ZipEntry;

/** Observable work only: bytes read, resources committed, or elapsed time in an opaque operation. */
final class GenerationProgress2937 implements Core80.Progress, Closeable {
    private static final long INTERVAL = 250000000L;
    private final Core80.Progress target;
    private final Timer timer;
    private String stage;
    private long started, lastReport, bytes, totalBytes=-1, files, totalFiles=-1;
    private int first, last;
    private boolean closed;

    GenerationProgress2937(Core80.Progress target) {
        this.target=target;
        timer=new Timer("Crownless-build-progress",true);
        timer.scheduleAtFixedRate(new TimerTask(){public void run(){pulse();}},1000,1000);
    }
    @Override public synchronized void set(String text,int percent) {
        begin(text,-1,-1,percent,percent);
    }
    synchronized void begin(String text,long byteTotal,long fileTotal,int from,int to) {
        if(closed)return;
        stage=text;started=System.nanoTime();lastReport=0;bytes=0;files=0;
        totalBytes=byteTotal;totalFiles=fileTotal;first=from;last=to;emit(true);
    }
    synchronized void read(long count) {
        if(count<0)throw new IllegalArgumentException("Negative progress");
        bytes+=count;emit(totalBytes>=0 && bytes>=totalBytes);
    }
    synchronized void committed(long count) {
        if(count<0)throw new IllegalArgumentException("Negative progress");
        bytes+=count;files++;emit(totalFiles>=0 && files>=totalFiles);
    }
    synchronized void completed() {emit(true);}
    private synchronized void pulse() {emit(true);}
    private int phasePercent() {
        if(totalBytes>0)return (int)Math.min(100,bytes*100L/totalBytes);
        if(totalFiles>0)return (int)Math.min(100,files*100L/totalFiles);
        return -1;
    }
    private void emit(boolean force) {
        if(closed||stage==null)return;
        long now=System.nanoTime();
        if(!force && lastReport!=0 && now-lastReport<INTERVAL)return;
        lastReport=now;
        StringBuilder text=new StringBuilder(stage);
        if(totalBytes>=0)text.append(String.format(Locale.ROOT,"：%.1f / %.1f MB",bytes/1048576d,totalBytes/1048576d));
        if(totalFiles>=0)text.append(" · ").append(files).append(" / ").append(totalFiles).append(" 项");
        else if(files>0)text.append(" · 已处理 ").append(files).append(" 项");
        int phase=phasePercent();
        if(phase>=0)text.append(" · 阶段 ").append(phase).append('%');
        long seconds=Math.max(0,(now-started)/1000000000L);
        text.append(" · 已用 ");
        if(seconds>=60)text.append(seconds/60).append("分");
        text.append(seconds%60).append("秒");
        target.set(text.toString(),phase<0?first:first+(last-first)*phase/100);
    }
    @Override public synchronized void close(){closed=true;timer.cancel();timer.purge();}

    String hash(File input,String name,int from,int to)throws Exception {
        begin(name,input.length(),-1,from,to);
        MessageDigest h=MessageDigest.getInstance("SHA-256");
        try(InputStream in=new FileInputStream(input)){
            byte[] b=new byte[1024*1024];
            for(int n;(n=in.read(b))!=-1;){h.update(b,0,n);read(n);}
        }
        completed();return PatchEngine.hex(h.digest());
    }

    static final class Inventory {
        final long bytes,files;
        Inventory(long bytes,long files){this.bytes=bytes;this.files=files;}
        Inventory plus(Inventory other){return bytes<0||other.bytes<0?new Inventory(-1,-1):new Inventory(bytes+other.bytes,files+other.files);}
    }
    /** Read the nested ZIP's small directory, without decompressing the resource payload a second time. */
    static Inventory inventory(File installer,String name)throws Exception {
        try(RandomAccessFile in=new RandomAccessFile(installer,"r")){
            Core80.Entry match=null;
            for(Core80.Entry e:Core80.index(in.getChannel()).entries)if(e.name.equals(name)){match=e;break;}
            if(match==null||match.method!=ZipEntry.STORED)return new Inventory(-1,-1);
            byte[] local=Core80.read(in.getChannel(),match.offset,30);
            long start=match.offset+30+Core80.u16(local,26)+Core80.u16(local,28),size=match.size;
            int length=(int)Math.min(size,65557);byte[] tail=Core80.read(in.getChannel(),start+size-length,length);
            int end=-1;
            for(int p=length-22;p>=0;p--)if(Core80.u32(tail,p)==0x06054b50L&&p+22+Core80.u16(tail,p+20)==length){end=p;break;}
            if(end<0)return new Inventory(-1,-1);
            long cdOffset=Core80.u32(tail,end+16),cdBytes=Core80.u32(tail,end+12);
            int count=Core80.u16(tail,end+10);
            if(cdBytes>8*1024*1024||cdOffset+cdBytes!=size-length+end)return new Inventory(-1,-1);
            byte[] cd=Core80.read(in.getChannel(),start+cdOffset,(int)cdBytes);long expanded=0;int cursor=0;
            for(int i=0;i<count;i++){
                if(cursor+46>cd.length||Core80.u32(cd,cursor)!=0x02014b50L)return new Inventory(-1,-1);
                expanded+=Core80.u32(cd,cursor+24);
                cursor+=46+Core80.u16(cd,cursor+28)+Core80.u16(cd,cursor+30)+Core80.u16(cd,cursor+32);
            }
            return cursor==cd.length?new Inventory(expanded,count):new Inventory(-1,-1);
        }
    }
}
