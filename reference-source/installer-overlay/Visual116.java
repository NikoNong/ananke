package cn.lucian.ttzl.workbench;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.*;
import java.util.zip.*;

/** Deduplicated fonts and original art; existing multi-sprite PNGs carry pixel differences only. */
final class Visual116 {
    static final String ARCHIVE="assets/independent114/visual.zip";
    interface Writer { void write(String path,byte[] value,boolean compressed) throws Exception; }

    static final class Asset {
        final String kind, method, source, result, blob, path;
        Asset(String[] fields) {
            kind=fields[0]; method=fields[1]; source=fields[2]; result=fields[3]; blob=fields[4]; path=fields[5];
        }
    }

    static byte[] member(InputStream in,int limit) throws IOException {
        ByteArrayOutputStream out=new ByteArrayOutputStream();
        byte[] buffer=new byte[32768];
        for(int n;(n=in.read(buffer))!=-1;){
            if(n>limit-out.size())throw new IOException("界面素材文件过大");
            out.write(buffer,0,n);
        }
        return out.toByteArray();
    }

    static Map<String,Asset> readIndex(ZipInputStream entries) throws IOException {
        ZipEntry e=entries.getNextEntry();
        if(e==null||!e.getName().equals("index.tsv"))throw new IOException("缺少界面素材目录");
        String[] lines=new String(member(entries,192*1024),StandardCharsets.UTF_8).split("\n");
        if(lines.length<2||lines.length>400||!lines[0].equals("CrownlessVisual116"))throw new IOException("界面素材目录异常");
        Map<String,Asset> result=new LinkedHashMap<>();
        for(int i=1;i<lines.length;i++){
            String[] f=lines[i].split("\t",-1);
            if(f.length!=6)throw new IOException("界面素材记录不完整");
            Asset a=new Asset(f);
            if(!(a.kind.equals("F")||a.kind.equals("P"))||!(a.method.equals("S")||a.method.equals("D"))||
               !(a.source.equals("-")||a.source.matches("[0-9a-f]{64}"))||!a.result.matches("[0-9a-f]{64}")||
               !a.blob.matches("[0-9a-f]{64}")||!VisualPaths116.ALLOWED.contains(a.path)||
               (a.kind.equals("F") && !a.result.equals(a.blob))||result.put(a.path,a)!=null)
                throw new IOException("界面素材记录不匹配");
        }
        if(!result.keySet().equals(VisualPaths116.ALLOWED))throw new IOException("界面素材不全");
        return result;
    }

    static void install(ZipFile original,ZipFile tool,Writer writer) throws Exception {
        install(original,tool,writer,null);
    }
    static void install(ZipFile original,ZipFile tool,Writer writer,GenerationProgress2937 progress) throws Exception {
        Map<String,List<Asset>> byBlob=new HashMap<>();
        long bytesWritten=0;
        try(ZipInputStream zip=new ZipInputStream(tool.getInputStream(tool.getEntry(ARCHIVE)))){
            Map<String,Asset> index=readIndex(zip);
            if(progress!=null)progress.begin("生成界面素材",-1,index.size(),56,60);
            for(Asset a:index.values()){
                ZipEntry src=original.getEntry(a.path);
                if((src==null)!=a.source.equals("-") || (src!=null && src.getMethod()!=(a.method.equals("S")?0:8)))
                    throw new IOException("原版界面素材不匹配 " + a.path);
                byBlob.computeIfAbsent(a.blob,key->new ArrayList<>()).add(a);
            }
            for(ZipEntry entry;(entry=zip.getNextEntry())!=null;){
                String name=entry.getName();
                if(!name.startsWith("blobs/"))throw new IOException("未知的界面素材文件");
                String key=name.substring(6);
                List<Asset> targets=byBlob.remove(key);
                if(targets==null)throw new IOException("界面素材文件重复或未登记");
                byte[] payload=member(zip,32*1024*1024);
                if(!PatchEngine.hex(MessageDigest.getInstance("SHA-256").digest(payload)).equals(key))
                    throw new IOException("界面素材校验失败");
                for(Asset a:targets){
                    byte[] value=payload;
                    if(a.kind.equals("P")){
                        ZipEntry src=original.getEntry(a.path);
                        if(src==null)throw new IOException("图集缺少原图");
                        try(InputStream in=original.getInputStream(src)){value=PixelDelta116.apply(in,payload,a.result);}
                    }
                    bytesWritten+=value.length;
                    if(bytesWritten>192L*1024*1024)throw new IOException("界面素材超出总容量");
                    writer.write(a.path,value,a.method.equals("D"));
                    if(progress!=null)progress.committed(value.length);
                }
            }
            if(!byBlob.isEmpty())throw new IOException("界面素材文件缺失");
        }
    }
}
