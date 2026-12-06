package cn.lucian.ttzl.workbench;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.util.*;

/** Merge only audited, completed stock stages into an independently supplied stock export.
 * The stock Corps (all currencies, owned generals, inventory and development) is copied byte-for-byte.
 * Every stock reward/medal/purchase record and auxiliary file also stays with that stock export. */
public final class OriginalProgress150 {
    private OriginalProgress150() {}
    public static final class Result {
        public byte[] zip;
        public int added,improved,unlocked,chapters,ignored;
        public boolean changed;
        public String summary;
    }
    static final class Field {
        int number,wire;long value;byte[] raw,body;
    }
    static IOException bad(){return new IOException("存档结构不完整或存在重复记录，未生成兼容存档");}
    static long varint(byte[] bytes,int[] at) throws IOException {
        long value=0;
        for(int shift=0;shift<64;shift+=7){
            if(at[0]>=bytes.length)throw bad();int v=bytes[at[0]++]&255;
            if(shift==63&&(v&254)!=0)throw bad();
            value|=(long)(v&127)<<shift;if((v&128)==0)return value;
        }
        throw bad();
    }
    static List<Field> fields(byte[] bytes) throws IOException {
        List<Field> result=new ArrayList<>();int[] at={0};
        while(at[0]<bytes.length){
            if(result.size()>=100000)throw bad();int begin=at[0];long tag=varint(bytes,at);
            long n=tag>>>3;if(n<1||n>0x1fffffff)throw bad();
            Field f=new Field();f.number=(int)n;f.wire=(int)(tag&7);
            if(f.wire==0)f.value=varint(bytes,at);
            else if(f.wire==2){long size=varint(bytes,at);if(size<0||size>bytes.length-at[0])throw bad();
                f.body=Arrays.copyOfRange(bytes,at[0],at[0]+(int)size);at[0]+=(int)size;}
            else if(f.wire==1||f.wire==5){at[0]+=f.wire==1?8:4;if(at[0]>bytes.length)throw bad();}
            else throw bad();
            f.raw=Arrays.copyOfRange(bytes,begin,at[0]);result.add(f);
        }
        return result;
    }
    static Field single(List<Field> list,int number,int wire,boolean required) throws IOException {
        Field found=null;for(Field f:list)if(f.number==number){if(found!=null||f.wire!=wire)throw bad();found=f;}
        if(found==null&&required)throw bad();return found;
    }
    static byte[] encoded(int number,long value){
        ByteArrayOutputStream out=new ByteArrayOutputStream();SaveZip96.putVarint(out,(long)number*8);SaveZip96.putVarint(out,value);return out.toByteArray();
    }
    static byte[] encoded(int number,byte[] body){
        ByteArrayOutputStream out=new ByteArrayOutputStream();SaveZip96.putVarint(out,(long)number*8+2);SaveZip96.putVarint(out,body.length);out.write(body,0,body.length);return out.toByteArray();
    }
    static byte[] join(List<Field> list){ByteArrayOutputStream out=new ByteArrayOutputStream();for(Field f:list)out.write(f.raw,0,f.raw.length);return out.toByteArray();}
    static byte[] replace(List<Field> list,int number,List<byte[]> replacement){
        ByteArrayOutputStream out=new ByteArrayOutputStream();boolean written=false;
        for(Field f:list){
            if(f.number!=number){out.write(f.raw,0,f.raw.length);continue;}
            if(!written){for(byte[] raw:replacement)out.write(raw,0,raw.length);written=true;}
        }
        if(!written)for(byte[] raw:replacement)out.write(raw,0,raw.length);
        return out.toByteArray();
    }
    static byte[] stage(int id,int stars){
        ByteArrayOutputStream out=new ByteArrayOutputStream();byte[] a=encoded(1,id),b=encoded(2,stars);
        out.write(a,0,a.length);out.write(b,0,b.length);return encoded(2,out.toByteArray());
    }
    static LinkedHashMap<Integer,Integer> stages(List<Field> progress,Map<Integer,byte[]> raw) throws IOException {
        LinkedHashMap<Integer,Integer> rows=new LinkedHashMap<>();
        for(Field field:progress)if(field.number==2){
            if(field.wire!=2)throw bad();List<Field> entry=fields(field.body);
            Field id=single(entry,1,0,true),star=single(entry,2,0,false);
            long value=star==null?0:star.value;
            if(id.value<1||id.value>Integer.MAX_VALUE||value<0||value>3||rows.containsKey((int)id.value))throw bad();
            rows.put((int)id.value,(int)value);if(raw!=null)raw.put((int)id.value,field.raw);
        }
        return rows;
    }
    static Set<Integer> scalars(List<Field> list,int number) throws IOException {
        Set<Integer> values=new LinkedHashSet<>();
        for(Field f:list)if(f.number==number){
            if(f.wire==0){if(f.value<0||f.value>Integer.MAX_VALUE)throw bad();values.add((int)f.value);}
            else if(f.wire==2){int[] at={0};while(at[0]<f.body.length){long v=varint(f.body,at);if(v<0||v>Integer.MAX_VALUE)throw bad();values.add((int)v);}}
            else throw bad();
        }
        return values;
    }
    static byte[] originalHeader(byte[] previous,byte[] body){
        byte[] out=new byte[28+body.length];System.arraycopy(previous,0,out,0,8);
        for(int i=0;i<4;i++)out[8+i]=(byte)(body.length>>>(8*i));
        System.arraycopy(SaveZip96.md5(body,0,body.length,"ew6android"),0,out,12,16);
        System.arraycopy(body,0,out,28,body.length);return out;
    }
    static void stockReference(SaveZip96.Pack pack) throws IOException {
        for(String name:pack.files.keySet())if(name.startsWith("crownless_"))
            throw new IOException("底档是 Crownless 存档。请另选原版 Purgatory "+BuildSpec92.SOURCE_VERSION+" 刚导出的存档");
        byte[] main=pack.files.get(SaveZip96.HQ);SaveZip96.checkHq(main);
        for(String name:Arrays.asList(SaveZip96.HQ,SaveZip96.HQ_BAK)){
            byte[] data=pack.files.get(name);if(data==null)continue;SaveZip96.checkHq(data);
            if(SaveZip96.isCrownless(data)||SaveZip96.u32(data,4)!=117||SaveZip96.hasProgression104(data,28,data.length,0))
                throw new IOException("底档需要使用原版 Purgatory "+BuildSpec92.SOURCE_VERSION+" 导出的存档，不能选 Crownless 的备份");
        }
        String uuid=SaveZip96.uuid(pack.files.get(SaveZip96.UUID));
        if(uuid==null||!uuid.equals(SaveZip96.deviceId(main)))
            throw new IOException("底档的设备记录不完整。请从原版重新导出，所选文件没有改动");
    }
    public static Result convert(byte[] crownlessZip,byte[] originalZip) throws IOException {
        SaveZip96.Pack source=SaveZip96.read(crownlessZip),stock=SaveZip96.read(originalZip);
        if(source.files.containsKey("crownless_test_profile150.cfg"))
            throw new IOException("个人全解锁测试档不能导回原版，请选择正常游玩的存档");
        stockReference(stock);
        byte[] sourceHQ=source.files.get(SaveZip96.HQ),stockHQ=stock.files.get(SaveZip96.HQ);
        SaveZip96.checkHq(sourceHQ);SaveZip96.checkHq(stockHQ);
        List<Field> sourceRoot=fields(Arrays.copyOfRange(sourceHQ,28,sourceHQ.length));
        List<Field> stockRoot=fields(Arrays.copyOfRange(stockHQ,28,stockHQ.length));
        single(stockRoot,1,2,true);
        Field srcProgress=single(sourceRoot,2,2,true),dstProgress=single(stockRoot,2,2,true);
        List<Field> from=fields(srcProgress.body),to=fields(dstProgress.body);
        Map<Integer,byte[]> raw=new LinkedHashMap<>();
        LinkedHashMap<Integer,Integer> base=stages(to,raw),incoming=stages(from,null);
        Set<Integer> all=new HashSet<>();for(int id:OriginalCatalog150.ALL_STAGES)all.add(id);
        if(!all.containsAll(base.keySet()))throw new IOException("底档含有当前原版未收录的关卡，请确认原版版本和存档来源");
        Map<Integer,int[]> allowed=new HashMap<>();for(int[] row:OriginalCatalog150.ROWS)allowed.put(row[0],row);
        Set<Integer> chapters=scalars(to,3),extraChapters=new TreeSet<>();Result result=new Result();
        for(Map.Entry<Integer,Integer> entry:incoming.entrySet()){
            int id=entry.getKey(),stars=entry.getValue();int[] row=allowed.get(id);
            if(row==null){result.ignored++;continue;}
            if(stars==0)continue; // Do not transfer full-unlock flags or unplayed access.
            Integer old=base.get(id);
            if(old==null||stars>old){
                if(old==null)result.added++;else result.improved++;
                base.put(id,stars);raw.put(id,stage(id,stars));
            }
            for(int i=2;i<2+row[1];i++)if(!base.containsKey(row[i])){
                base.put(row[i],0);raw.put(row[i],stage(row[i],0));result.unlocked++;
            }
            for(int i=2+row[1];i<row.length;i++)if(!chapters.contains(row[i]))extraChapters.add(row[i]);
        }
        result.chapters=extraChapters.size();result.changed=result.added+result.improved+result.unlocked+result.chapters>0;
        if(!result.changed){result.zip=originalZip.clone();result.summary="原版已包含所有可同步的关卡进度，无需导入。";return result;}
        List<byte[]> mergedStages=new ArrayList<>();for(int id:base.keySet())mergedStages.add(raw.get(id));
        byte[] progress=replace(to,2,mergedStages);
        ByteArrayOutputStream merged=new ByteArrayOutputStream();merged.write(progress,0,progress.length);
        for(int id:extraChapters){byte[] field=encoded(3,id);merged.write(field,0,field.length);}
        byte[] root=replace(stockRoot,2,Collections.singletonList(encoded(2,merged.toByteArray())));
        byte[] output=originalHeader(stockHQ,root);SaveZip96.checkHq(output);
        // Verify every non-progress root byte, including all assets and identity, remains exact.
        List<Field> after=fields(root);
        if(!Arrays.equals(replace(stockRoot,2,Collections.emptyList()),replace(after,2,Collections.emptyList())))throw bad();
        List<Field> afterProgress=fields(single(after,2,2,true).body);
        if(!Arrays.equals(replace(fields(replace(to,2,Collections.emptyList())),3,Collections.emptyList()),
                          replace(fields(replace(afterProgress,2,Collections.emptyList())),3,Collections.emptyList())))throw bad();
        LinkedHashMap<String,byte[]> outputFiles=new LinkedHashMap<>(stock.files);
        outputFiles.put(SaveZip96.HQ,output);outputFiles.put(SaveZip96.HQ_BAK,output);
        result.zip=SaveZip96.write(outputFiles,"Purgatory "+BuildSpec92.SOURCE_VERSION+" compatible progress; stock assets preserved");
        result.summary="新增通关记录："+result.added+"\n提升星数："+result.improved+"\n解锁后续关卡："+result.unlocked+
            "\n开放章节："+result.chapters+"\n跳过二创或不兼容关卡："+result.ignored+
            "\n\n金币、勋章、人物、装备、养成和已有领奖记录均沿用你选的原版底档。"+
            "\n不会携带二创物品、战法、征服战局或测试资源。请使用原版刚导出的底档，避免覆盖之后的新进度。";
        return result;
    }
}
