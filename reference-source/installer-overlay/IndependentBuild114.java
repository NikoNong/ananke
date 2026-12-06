package cn.lucian.ttzl.workbench;

import com.android.apksig.internal.util.ChainedDataSource;
import com.android.apksig.util.DataSource;
import com.android.apksig.util.DataSources;
import java.io.*;
import java.nio.ByteBuffer;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.security.PrivateKey;
import java.security.cert.X509Certificate;
import java.util.*;
import java.util.zip.*;

/** Build the separate Crownless application from a read-only Purgatory APK. */
final class IndependentBuild114 {
    static final String FILE_NAME = "Purgatory-Crownless.apk";
    static final String ENGINE = "lib/arm64-v8a/libeuropean-war-6w.so";
    static final String CATALOG = "assets/ew6guard/runtime.gidx";
    static final String ISSUED_CATALOG = "assets/independent114/publisher-registration.bin";
    private static final String ASSETS = "assets/independent114/";
    private static final String CONTENT = "assets/content107/content.apk";
    private static final int MIB = 1024 * 1024;
    // Total expanded resource budget across entries, not a single allocation.
    // HD maps, campaign covers and music exceed 256 MiB in total. Members are
    // still processed one at a time with the unchanged 32 MiB per-entry limit.
    private static final long MAX_PATCH_BYTES = ConquestRelease2928.MAX_EXPANDED;

    static boolean localizedTitle(String path) {
        return path.equals("assets/image/tex_title_hd_tw.png") || path.equals("assets/image/tex_title_hd_en.webp")
            || path.equals("assets/image/tex_title_hd_ja.webp") || path.equals("assets/image/tex_title_hd_ko.webp");
    }

    // Shared presentation assets reviewed in map_art2922_pack/manifest.json.
    // These exact replacements retain their original resource authentication;
    // the selected original and complete content payload are still SHA-bound.
    static boolean reviewedPresentation2922(String path) {
        return path.equals("assets/buildings_hd.png") || path.equals("assets/buildings_hd.xml")
            || path.equals("assets/terrain.webp") || path.equals("assets/terrain_hd.png")
            || path.equals("assets/terrain_hd.xml")
            || path.equals("assets/map_sea.pkm") || path.equals("assets/map_sea@2x.pkm")
            || path.equals("assets/ew7_visuals/ocean/map_sea.png")
            || path.equals("assets/ew7_visuals/ocean/map_sea@2x.png")
            || path.equals("assets/shader/ew7_cloud.fsh") || path.equals("assets/shader/ew7_sea.fsh")
            || path.equals("assets/image/conquest_5.webp") || path.equals("assets/image/conquest_25.webp");
    }

    // Exact reviewed resources, authenticated and sealed by the release build.
    // The selected original and the complete add.zip are both checked before use.
    static boolean reviewedGameplay135(String path) {
        switch (path) {
            case "assets/data/ew7_visuals/mesh/WuTianXinXuan1.mesh":
            case "assets/data/ew7_visuals/mesh/ZhiTianXinChang1.mesh":
            case "assets/map5.bin":
            case "assets/map5_hd.bin":
            case "assets/world5.bin":
            case "assets/data/GeneralAbilitySettings.json":
            case "assets/data/GeneralSettings.json":
            case "assets/json/FacilitySettings.json":
            case "assets/json/GeneralAbilitySettings.json":
            case "assets/json/GeneralSettings.json":
            case "assets/json_e/FacilitySettings.json":
            case "assets/stage/conquest1.btl":
            case "assets/stage/conquest10.btl":
            case "assets/stage/conquest11.btl":
            case "assets/stage/conquest13.btl":
            case "assets/stage/conquest14.btl":
            case "assets/stage/conquest15.btl":
            case "assets/stage/conquest16.btl":
            case "assets/stage/conquest17.btl":
            case "assets/stage/conquest19.btl":
            case "assets/stage/conquest2.btl":
            case "assets/stage/conquest20.btl":
            case "assets/stage/conquest21.btl":
            case "assets/stage/conquest22.btl":
            case "assets/stage/conquest23.btl":
            case "assets/stage/conquest24.btl":
            case "assets/stage/conquest25.btl":
            case "assets/stage/conquest26.btl":
            case "assets/stage/conquest28.btl":
            case "assets/stage/conquest29.btl":
            case "assets/stage/conquest3.btl":
            case "assets/stage/conquest30.btl":
            case "assets/stage/conquest31.btl":
            case "assets/stage/conquest4.btl":
            case "assets/stage/conquest5.btl":
            case "assets/stage/conquest6.btl":
            case "assets/stage/conquest7.btl":
            case "assets/stage/conquest8.btl":
            case "assets/stage/conquest9.btl":
                return true;
            default:
                break;
        }
        return path.equals("assets/layout.xml") || path.equals("assets/config/ew6_buff.xml")
            || path.equals("assets/lua/gs_greenbox.lua") || path.equals("assets/font_resource.xml")
            || path.equals("assets/json/GalleryMusicSettings.json")
            || path.equals("assets/json/GallerySceneSettings.json")
            || path.equals("assets/json/BgmPackSettings.json")
            || path.equals("assets/lua/ew6_ws_engine.lua")
            || path.equals("assets/lua/gs_initcorps.json")
            || path.equals("assets/image/image_ui_hd2.xml")
            || path.equals("assets/json/ConquerSettings.json")
            || path.equals("assets/json/SkillSettings.json")
            || path.equals("assets/data/SkillSettings.json")
            || path.equals("assets/json/EquipmentSettings.json")
            || path.equals("assets/data/EquipmentSettings.json")
            || path.equals("assets/json/BuffSettings.json")
            || path.equals("assets/data/BuffSettings.json")
            || path.equals("assets/BuffSettings.json")
            || path.equals("assets/json/ConquerCountrySettings.json")
            || path.equals("assets/diplomacy/ConquerDiplomacyCountrySettings.json");
    }

    private static InputStream open(ZipFile zip, String name) throws IOException {
        ZipEntry entry = zip.getEntry(name);
        if (entry == null || entry.isDirectory()) throw new IOException("安装包缺少文件 " + name);
        return zip.getInputStream(entry);
    }

    private static String digest(byte[] value) throws Exception {
        return PatchEngine.hex(MessageDigest.getInstance("SHA-256").digest(value));
    }

    static void verifyFile(ZipFile zip, String name, String expected) throws Exception {
        MessageDigest digest = MessageDigest.getInstance("SHA-256");
        try (InputStream in = open(zip, name)) {
            byte[] buffer = new byte[65536];
            for (int size; (size = in.read(buffer)) != -1;) digest.update(buffer, 0, size);
        }
        if (!PatchEngine.hex(digest.digest()).equals(expected)) throw new IOException("补丁文件校验失败 " + name);
    }

    static void verifyFileProgress(ZipFile zip,String name,String expected,GenerationProgress2937 live,String title,int from,int to)throws Exception {
        if(live==null){verifyFile(zip,name,expected);return;}
        ZipEntry entry=zip.getEntry(name);
        if(entry==null)throw new IOException("安装包缺少文件 "+name);
        live.begin(title,entry.getSize(),-1,from,to);
        MessageDigest digest=MessageDigest.getInstance("SHA-256");
        try(InputStream in=open(zip,name)){
            byte[] buffer=new byte[65536];
            for(int size;(size=in.read(buffer))!=-1;){digest.update(buffer,0,size);live.read(size);}
        }
        if(!PatchEngine.hex(digest.digest()).equals(expected))throw new IOException("补丁文件校验失败 "+name);
        live.completed();
    }

    private static byte[] gameplay(ZipFile original, ZipFile installer, Properties plan) throws Exception {
        int finalSize = Integer.parseInt(plan.getProperty("engineBytes"));
        ZipEntry engine = original.getEntry(ENGINE);
        if (engine == null || finalSize < engine.getSize() || finalSize > 64 * MIB) throw new IOException("游戏引擎版本不匹配");
        byte[] result = new byte[finalSize];
        int length = (int) engine.getSize();
        try (DataInputStream in = new DataInputStream(open(original, ENGINE))) {
            in.readFully(result, 0, length);
            if (in.read() != -1) throw new IOException("游戏引擎长度不匹配");
        }
        MessageDigest base = MessageDigest.getInstance("SHA-256");
        base.update(result, 0, length);
        if (!PatchEngine.hex(base.digest()).equals(plan.getProperty("engineBase"))) throw new IOException("游戏引擎校验失败");
        byte[] delta = Core80.readAll(open(installer, ASSETS + "game.delta"), 16 * MIB);
        long last = 0;
        for (int cursor = 0; cursor < delta.length;) {
            if (delta.length - cursor < 8) throw new IOException("引擎补丁不完整");
            long offset = Core80.u32(delta, cursor), size = Core80.u32(delta, cursor+4);
            cursor += 8;
            if (size == 0 || offset < last || offset + size > finalSize || size > delta.length - cursor)
                throw new IOException("引擎补丁范围不匹配");
            for (int i = 0; i < size; i++) result[(int)offset+i] ^= delta[cursor+i];
            cursor += (int)size;
            last = offset + size;
        }
        if (!digest(result).equals(plan.getProperty("engineResult"))) throw new IOException("游戏引擎生成失败");
        return result;
    }

    // Only read the publisher artifact embedded in the signed Installer by the release build.
    static void addPublisherCatalog(ZipFile stock, ZipFile tool, Properties plan, Visual116.Writer writer) throws Exception {
        String expected = plan.getProperty("publisherCatalogSHA256");
        if (expected == null) return;
        byte[] catalog = Core80.readAll(open(tool, ISSUED_CATALOG), 16 * MIB);
        if (!expected.equals(digest(catalog))) throw new IOException("资源登记文件与安装工具不匹配");
        writer.write(CATALOG, catalog, stock.getEntry(CATALOG).getMethod() == ZipEntry.DEFLATED);
    }

    /** Original ZIP members are physically contiguous in the pinned release. Only reference live
     * local records, in runs. Preserving offsets modulo 16 KiB keeps existing mmap alignment. */
    private static final class StockSections {
        final List<DataSource> parts = new ArrayList<>();
        final List<byte[]> entries = new ArrayList<>();
        long size;
        void align(long reference) {
            int zeros = (int)((reference - size) & 16383);
            if (zeros != 0) {
                parts.add(DataSources.asDataSource(ByteBuffer.allocate(zeros)));
                size += zeros;
            }
        }
        StockSections(RandomAccessFile patch, long patchBytes, RandomAccessFile src, Core80.Archive stock,
                      Set<String> replaced) throws Exception {
            // Android's ZIP reader requires a real local header at byte zero. Put the new local
            // records first so alignment padding only occurs between records.
            parts.add(DataSources.asDataSource(patch,0,patchBytes));
            size = patchBytes;
            List<Core80.Entry> physical = new ArrayList<>(stock.entries);
            Collections.sort(physical, (a,b) -> Long.compare(a.offset,b.offset));
            int first = 0;
            while (first < physical.size()) {
                Core80.Entry start = physical.get(first);
                if (replaced.contains(start.name) || Core80.signature(start.name)) { first++; continue; }
                align(start.offset);
                long delta = size - start.offset;
                int end = first;
                while (end < physical.size()) {
                    Core80.Entry entry = physical.get(end);
                    if (replaced.contains(entry.name) || Core80.signature(entry.name)) break;
                    Core80.p32(entry.cd,42,entry.offset + delta);
                    entries.add(entry.cd);
                    end++;
                }
                Core80.Entry last = physical.get(end-1);
                byte[] local = Core80.read(src.getChannel(),last.offset,30);
                if (Core80.u32(local,0)!=0x04034b50L || (Core80.u16(local,6)&8)!=0)
                    throw new IOException("原包 ZIP 结构不匹配");
                long limit = last.offset + 30 + Core80.u16(local,26) + Core80.u16(local,28) + last.packed;
                if (limit > stock.directory || (end<physical.size() && limit!=physical.get(end).offset))
                    throw new IOException("原包 ZIP 条目边界不匹配");
                long length = limit - start.offset;
                parts.add(DataSources.asDataSource(src,start.offset,length));
                size += length; first = end;
            }
        }
    }

    private static final class Patch {
        final RandomAccessFile tail;
        final Map<String,byte[]> directory = new LinkedHashMap<>();
        final Set<String> original;
        final SplitResources2930 split;
        LocalRegistration129 registration;
        GenerationProgress2937 progress;
        long expanded;
        Patch(RandomAccessFile tail, Set<String> original, SplitResources2930 split) {
            this.tail = tail; this.original = original; this.split = split;
        }
        void write(String path, byte[] value, boolean compress) throws Exception {
            if (directory.containsKey(path) || split != null && split.contains(path)) throw new IOException("补丁有重复文件 " + path);
            directory.put(path, Core80.append(tail,path,value,compress));
            if (registration != null) registration.record(path, value);
        }
        void add(ZipFile tool, String name, boolean content) throws Exception {
            try (ZipInputStream zip = new ZipInputStream(open(tool, name))) {
                for (ZipEntry item; (item = zip.getNextEntry()) != null;) {
                    String path = item.getName();
                    if (content && (path.equals("AndroidManifest.xml") || path.equals("resources.arsc"))) {
                        if (split != null) split.structure(path, zip, item.getMethod() == ZipEntry.DEFLATED);
                        else zip.closeEntry();
                        if(progress!=null)progress.committed(Math.max(0,item.getSize()));
                        continue;
                    }
                    if (item.isDirectory() || path.startsWith("/") || path.contains("..") || path.contains("\\") || path.indexOf(0) >= 0)
                        throw new IOException("补丁文件名异常");
                    boolean own = path.startsWith("assets/crownless/") || path.startsWith("assets/image/crownless/");
                    boolean allowed = content
                        ? (path.startsWith("assets/") && (!original.contains(path) || path.startsWith("assets/audio/")
                            || reviewedPresentation2922(path) || GrokEdition2925.reviewedContent(path) || Frontier2926.reviewedContent(path) || ConquestRelease2928.reviewedContent(path)))
                        : (own || GrokEdition2925.reviewedAddition(path) || Frontier2926.reviewedAddition(path) || ConquestRelease2928.reviewedAddition(path) || path.equals("assets/purgatory/build.json") || path.equals("classes6.dex") && !original.contains(path)
                            || path.equals("lib/arm64-v8a/libcrownless_diagnostics.so") && !original.contains(path)
                            || path.equals("assets/audio/sfx_era_turn2918.wav") && !original.contains(path)
                            || !original.contains(path) && (path.equals("assets/map/map5_1089.pkm") || path.equals("assets/map/map5_1089@2x.pkm") || path.equals("assets/map/map5_1090.pkm") || path.equals("assets/map/map5_1090@2x.pkm"))
                            || path.equals("AndroidManifest.xml") || path.equals("resources.arsc")
                            || original.contains(path) && (reviewedGameplay135(path) || localizedTitle(path)
                                || path.startsWith("res/mipmap-") && path.endsWith(".png")));
                    if (!allowed) throw new IOException("补丁与原版文件冲突 " + path);
                    ByteArrayOutputStream out = new ByteArrayOutputStream();
                    byte[] buffer = new byte[16384];
                    for (int n; (n = zip.read(buffer)) != -1;) {
                        if (out.size() + n > 32 * MIB || (expanded += n) > MAX_PATCH_BYTES) throw new IOException("补丁资源超出大小限制");
                        out.write(buffer, 0, n);
                    }
                    byte[] data = out.toByteArray();
                    if (split != null && SplitResources2930.selected(path, data, original)) {
                        if (directory.containsKey(path)) throw new IOException("补丁有重复文件 " + path);
                        split.write(path, data, item.getMethod() == ZipEntry.DEFLATED, true);
                        if (registration != null) registration.record(path, data);
                    } else write(path, data, item.getMethod() == ZipEntry.DEFLATED);
                    if(progress!=null)progress.committed(data.length);
                }
            }
        }
        void finish(StockSections stock) throws IOException {
            List<byte[]> entries = new ArrayList<>(directory.values());
            entries.addAll(stock.entries);
            long central = tail.getFilePointer();
            for (byte[] entry : entries) tail.write(entry);
            long size = tail.getFilePointer() - central;
            if (stock.size + size + 22 >= 0xffffffffL || entries.size() >= 65535) throw new SplitResources2930.Capacity("生成的 APK 超出 ZIP 大小限制");
            byte[] eocd = new byte[22];
            Core80.p32(eocd,0,0x06054b50);
            Core80.p16(eocd,8,entries.size());
            Core80.p16(eocd,10,entries.size());
            Core80.p32(eocd,12,size);
            Core80.p32(eocd,16,stock.size);
            tail.write(eocd);
        }
    }

    static File splitFor(File base) throws Exception { return SplitResources2930.locate(base); }

    static void clearInterrupted(File dir) throws IOException {
        File[] files = dir.listFiles();
        if (files == null) return;
        for (File file : files) {
            String name=file.getName();
            if ((name.equals("selected-original.tmp") || name.equals("signing-check.apk")
                || name.matches("(?:patch-[0-9]+[.]tmp|game-[0-9]+[.]apk|split-[0-9]+[.](?:tmp|apk))")) && file.isFile() && !file.delete())
                throw new IOException("上次生成的临时文件无法清理");
        }
    }
    static synchronized File build(File source, File output, File installer, PrivateKey key, X509Certificate cert,
                      Core80.Progress progress) throws Exception {
        if (!output.isDirectory() && !output.mkdirs()) throw new IOException("无法创建生成目录");
        File result = new File(output, FILE_NAME);
        File signed = File.createTempFile("game-", ".apk", output);
        try (GenerationProgress2937 live=new GenerationProgress2937(progress)) {
            assemble(source, installer, output, signed, key, cert, live);
            Files.move(signed.toPath(),result.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);
            live.set("生成完成",100);
            return result;
        } finally {
            signed.delete();
        }
    }

    /** The signed release plan chooses the native-compatible packaging route. */
    static boolean splitRequested(Properties plan) throws IOException {
        if (!Core80.PROFILE.equals(plan.getProperty("profile")) || !Core80.SOURCE_SHA.equals(plan.getProperty("original")))
            throw new IOException("补丁与原版不匹配");
        String route = plan.getProperty("packaging");
        if ("single-base".equals(route)) return false;
        if ("base-and-split".equals(route)) return true;
        throw new IOException("安装工具缺少已核验的打包方案，请更新安装工具");
    }

    static void assemble(File source, File installer, File scratch, File signed,
                         PrivateKey key, X509Certificate cert, Core80.Progress progress) throws Exception {
        final boolean splitMode;
        try (ZipFile tool = new ZipFile(installer)) {
            Properties plan = new Properties();
            plan.load(new ByteArrayInputStream(Core80.readAll(open(tool, ASSETS + "patch.properties"), 8192)));
            splitMode = splitRequested(plan);
        }
        progress.set("核对原包",12);
        if(source.length()!=Core80.SOURCE_SIZE)throw new IOException(BuildSpec92.SOURCE_ERROR);
        String originalHash=progress instanceof GenerationProgress2937
            ? ((GenerationProgress2937)progress).hash(source,"核对原包",12,17) : Core80.sha(source);
        if (!Core80.SOURCE_SHA.equals(originalHash)) throw new IOException(BuildSpec92.SOURCE_ERROR);
        // No speculative full build or automatic fallback: a different route may
        // require different runtime support and must be approved in the release.
        assemblePass(source, installer, scratch, signed, key, cert, progress, splitMode);
    }

    private static void assemblePass(File source, File installer, File scratch, File signed, PrivateKey key,
                                     X509Certificate cert, Core80.Progress progress, boolean splitMode) throws Exception {
        File extra = File.createTempFile("patch-", ".tmp", scratch);
        try (SplitResources2930 split = splitMode ? new SplitResources2930(scratch) : null) {
            try (RandomAccessFile src = new RandomAccessFile(source,"r"); ZipFile stock = new ZipFile(source);
                 ZipFile tool = new ZipFile(installer); RandomAccessFile tail = new RandomAccessFile(extra,"rw")) {
                Properties plan = new Properties();
                try (InputStream in = open(tool,ASSETS + "patch.properties")) { plan.load(in); }
                if (splitRequested(plan) != splitMode) throw new IOException("安装工具的打包方案发生变化");
                GenerationProgress2937 live=progress instanceof GenerationProgress2937?(GenerationProgress2937)progress:null;
                verifyFileProgress(tool,CONTENT,plan.getProperty("content"),live,"核对配套资源",17,20);
                verifyFileProgress(tool,ASSETS + "add.zip",plan.getProperty("additions"),live,"核对游戏资源",20,23);
                verifyFileProgress(tool,Visual116.ARCHIVE,plan.getProperty("visuals"),live,"核对界面素材",23,24);
                Core80.Archive base = Core80.index(src.getChannel());
                Set<String> names = new HashSet<>();
                for (Core80.Entry item : base.entries) names.add(item.name);
                Patch patch = new Patch(tail,names,split);
                boolean localIdentity = "129".equals(plan.getProperty("localIdentityVersion"));
                if (localIdentity) {
                    if (plan.getProperty("publisherCatalogSHA256") != null)
                        throw new IOException("安装工具包含冲突的资源登记方式");
                    patch.registration = new LocalRegistration129(Core80.readAll(open(stock, CATALOG), 16 * MIB));
                }
                progress.set(splitMode ? "生成游戏和配套资源包" : "生成游戏",24);
                addPublisherCatalog(stock, tool, plan, patch::write);
                patch.write(ENGINE,gameplay(stock,tool,plan),false);
                if(live!=null){
                    GenerationProgress2937.Inventory totals=GenerationProgress2937.inventory(installer,ASSETS+"add.zip")
                        .plus(GenerationProgress2937.inventory(installer,CONTENT));
                    patch.progress=live;
                    live.begin(splitMode?"生成游戏和配套资源包":"生成游戏",totals.bytes,totals.files,24,56);
                }
                patch.add(tool,ASSETS+"add.zip",false);
                patch.add(tool,CONTENT,true);
                if(live!=null)live.completed();
                Visual116.install(stock,tool,patch::write,live);
                if (split != null) {
                    progress.set("签名并核对配套资源包",61);
                    split.finish(key,cert);
                    patch.write(SplitResources2930.HASH,split.marker(),false);
                    patch.write(SplitResources2930.FILES,split.listing(),true);
                }
                if (localIdentity) {
                    verifyFile(tool, ASSETS + "guard-template.bin", plan.getProperty("guardTemplateSHA256"));
                    verifyFile(tool, ASSETS + "certificate-envelope.bin", plan.getProperty("certificateEnvelopeSHA256"));
                    progress.set("登记启动资源",63);
                    Map<String, byte[]> bound = patch.registration.bind(
                        Core80.readAll(open(tool, ASSETS + "guard-template.bin"), MIB),
                        Core80.readAll(open(tool, ASSETS + "certificate-envelope.bin"), 1024), key, cert);
                    for (Map.Entry<String, byte[]> item : bound.entrySet())
                        patch.write(item.getKey(), item.getValue(), stock.getEntry(item.getKey()).getMethod() == ZipEntry.DEFLATED);
                }
                long patchBytes = tail.getFilePointer();
                StockSections kept = new StockSections(tail,patchBytes,src,base,patch.directory.keySet());
                patch.finish(kept);
                kept.parts.add(DataSources.asDataSource(tail,patchBytes,tail.length()-patchBytes));
                DataSource input = new ChainedDataSource(kept.parts.toArray(new DataSource[0]));
                progress.set("签名",65);
                Core80.sign(input,signed,key,cert);
            }
            progress.set("核对游戏",91);
            if (signed.length() >= 0xffffffffL) throw new SplitResources2930.Capacity("游戏主包超过 ZIP32 限制");
            Core80.verify(signed,cert);
            try (ZipFile built = new ZipFile(signed); ZipFile tool = new ZipFile(installer)) {
                Properties plan = new Properties();
                try (InputStream in = open(tool,ASSETS+"patch.properties")) { plan.load(in); }
                verifyFile(built, "AndroidManifest.xml", plan.getProperty("manifest"));
                verifyFile(built, "assets/purgatory/build.json", plan.getProperty("descriptor"));
                verifyFile(built, "assets/crownless/content.json", plan.getProperty("contentIndex"));
                if (plan.getProperty("publisherCatalogSHA256") != null)
                    verifyFile(built, CATALOG, plan.getProperty("publisherCatalogSHA256"));
                verifyFile(built, ENGINE, plan.getProperty("engineResult"));
                if (split != null) split.verifyBase(built);
                if ("129".equals(plan.getProperty("localIdentityVersion"))) {
                    progress.set("核对启动资源", 96);
                    // The signed split has not been published under its final hash name yet.
                    try (ZipFile content = split == null ? null : split.openSigned()) {
                        LocalRegistration129.verify(built, content,
                            Core80.readAll(open(tool, ASSETS + "guard-template.bin"), MIB),
                            Core80.readAll(open(tool, ASSETS + "certificate-envelope.bin"), 1024), cert);
                    }
                }
            }
            if (split != null) split.publish(signed.getCanonicalFile().getParentFile());
        } finally {
            extra.delete();
        }
    }
}
