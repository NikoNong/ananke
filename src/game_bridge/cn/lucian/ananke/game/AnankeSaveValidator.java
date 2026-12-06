package cn.lucian.ananke.game;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Base64;
import java.util.Date;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;
import java.util.zip.ZipEntry;
import java.util.zip.ZipException;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;

/**
 * Pure Java validator, metadata reader, ZIP/JSON codec, and transactional rollback engine
 * for ANANKE save packages (supports both Purgatory 12.5 YSAE and CWS1 formats).
 */
public final class AnankeSaveValidator {
    public static final String HQ = "headquarter.sav";
    public static final String HQ_BAK = "headquarter.bak";
    public static final String UUID_FILE = "uuid.sav";
    public static final String META_FILE = "ananke_save_meta.json";
    public static final long STOCK_MAGIC = 0x45415359L; // "YSAE"
    public static final long CROWNLESS_MAGIC = 0x31535743L; // "CWS1"

    static final int MAX_ENTRIES = 256;
    static final long MAX_FILE_BYTES = 32L * 1024L * 1024L;
    static final long MAX_TOTAL_BYTES = 128L * 1024L * 1024L;
    static final String TXN_DIR = ".ananke_save_txn";
    static final String BACKUP_DIR = ".ananke_save_backups";
    static final String BRIDGE_WORK_DIR = ".ananke_bridge_work";
    static final int TXN_MAGIC = 0x414E4B31; // "ANK1"
    private static long snapshotSeq = 0L;

    private static final Set<String> DEVICE_BOUND_FILES = new java.util.HashSet<>(Arrays.asList(
            UUID_FILE, "update.json", "newindex.json"
    ));

    private static final List<String> PROFILE_SIDECARS = Arrays.asList(
            "skin_stats.sav", "museum_stats.sav", "general_stars.sav", "commander_ability.sav",
            "senate_biography.sav", "senate_arena.sav", "senate_mail.sav", "senate_missions.sav",
            "rogue_journey.sav", "skin_luck.sav", "skin_luck_hq.sav", "other.sav"
    );

    // Fault injection hook for host transactional-rollback unit tests (0 = disabled).
    static int faultAfterMoveCountForTest = 0;

    private AnankeSaveValidator() {}

    public static String detectSaveFormatLabel(byte[] hq) {
        if (hq != null && hq.length >= 4 && u32(hq, 0) == CROWNLESS_MAGIC) {
            return "ANANKE 存档 (CWS1)";
        }
        return "原版 Purgatory 存档 (YSAE)";
    }

    public static File resolveGameSaveDir(File filesDir, File dataDir, File externalFilesDir) {
        List<File> candidates = new ArrayList<>();
        if (dataDir != null) candidates.add(dataDir);
        if (filesDir != null && !candidates.contains(filesDir)) candidates.add(filesDir);
        if (externalFilesDir != null && !candidates.contains(externalFilesDir)) candidates.add(externalFilesDir);
        for (File dir : candidates) {
            if (new File(dir, HQ).isFile()) {
                return dir;
            }
        }
        for (File dir : candidates) {
            if (new File(dir, UUID_FILE).isFile() || new File(dir, "settings.cfg").isFile()) {
                return dir;
            }
        }
        return filesDir != null ? filesDir : (dataDir != null ? dataDir : externalFilesDir);
    }

    static long u32(byte[] b, int off) {
        return (b[off] & 0xFFL)
                | ((b[off + 1] & 0xFFL) << 8)
                | ((b[off + 2] & 0xFFL) << 16)
                | ((b[off + 3] & 0xFFL) << 24);
    }

    static void putU32(byte[] b, int off, long val) {
        b[off] = (byte) (val & 0xFFL);
        b[off + 1] = (byte) ((val >>> 8) & 0xFFL);
        b[off + 2] = (byte) ((val >>> 16) & 0xFFL);
        b[off + 3] = (byte) ((val >>> 24) & 0xFFL);
    }

    static String domainForMagic(byte[] data) {
        return u32(data, 0) == CROWNLESS_MAGIC ? "crownless1" : "ew6android";
    }

    static byte[] md5(byte[] data, int off, int len, String domain) {
        try {
            MessageDigest md = MessageDigest.getInstance("MD5");
            md.update(data, off, len);
            md.update(domain.getBytes(StandardCharsets.US_ASCII));
            return md.digest();
        } catch (NoSuchAlgorithmException e) {
            throw new IllegalStateException(e);
        }
    }

    static byte[] sha256(byte[] data) {
        try {
            return MessageDigest.getInstance("SHA-256").digest(data);
        } catch (NoSuchAlgorithmException e) {
            throw new IllegalStateException(e);
        }
    }

    public static void checkHq(byte[] hq) throws IOException {
        if (hq == null || hq.length < 28) {
            throw new IOException("存档头损坏或文件不完整");
        }
        long magic = u32(hq, 0);
        if (magic != STOCK_MAGIC && magic != CROWNLESS_MAGIC) {
            throw new IOException("非法的存档魔数，仅支持 Purgatory 12.5 / ANANKE 存档");
        }
        long ver = u32(hq, 4);
        if (ver != 1L && ver != 115L && ver != 117L) {
            throw new IOException("存档版本号不匹配: " + ver);
        }
        long payloadLen = u32(hq, 8);
        if (payloadLen != hq.length - 28L) {
            throw new IOException("存档长度校验失败 (" + payloadLen + " != " + (hq.length - 28) + ")");
        }
        byte[] expect = md5(hq, 28, hq.length - 28, domainForMagic(hq));
        byte[] actual = Arrays.copyOfRange(hq, 12, 28);
        if (!Arrays.equals(expect, actual)) {
            throw new IOException("存档摘要 (MD5) 校验未通过，文件已损坏");
        }
    }

    static long readVarint(byte[] b, int[] pos) throws IOException {
        long res = 0;
        int shift = 0;
        while (pos[0] < b.length && shift <= 63) {
            int cur = b[pos[0]++] & 0xFF;
            res |= ((long) (cur & 0x7F)) << shift;
            if ((cur & 0x80) == 0) {
                return res;
            }
            shift += 7;
        }
        throw new IOException("Protobuf Varint 解析越界");
    }

    static void writeVarint(ByteArrayOutputStream out, long v) {
        while ((v & ~0x7FL) != 0L) {
            out.write((int) ((v & 0x7FL) | 0x80L));
            v >>>= 7;
        }
        out.write((int) v);
    }

    static int[] locateField3Span(byte[] hq) throws IOException {
        int[] at = new int[]{28};
        int[] found = null;
        while (at[0] < hq.length) {
            int start = at[0];
            long key = readVarint(hq, at);
            int wire = (int) (key & 7L);
            long field = key >>> 3;
            if (wire == 0) {
                readVarint(hq, at);
            } else if (wire == 1) {
                at[0] += 8;
            } else if (wire == 5) {
                at[0] += 4;
            } else if (wire == 2) {
                long len = readVarint(hq, at);
                int valStart = at[0];
                if (len < 0 || valStart + len > hq.length) {
                    throw new IOException("Protobuf length-delimited 字段越界");
                }
                at[0] = valStart + (int) len;
                if (field == 3L) {
                    found = new int[]{start, at[0], valStart, at[0]};
                }
            } else {
                throw new IOException("Protobuf 未知 wire type: " + wire);
            }
            if (at[0] > hq.length) {
                throw new IOException("Protobuf 解析溢出");
            }
        }
        return found;
    }

    public static String readDeviceUuid(byte[] uuidBytes) {
        if (uuidBytes == null || uuidBytes.length < 28 || uuidBytes.length > 4096 || u32(uuidBytes, 0) != 1L) {
            return null;
        }
        long sLen = u32(uuidBytes, 4);
        long tailLen = u32(uuidBytes, 8);
        if (sLen <= 0 || tailLen < 0 || sLen + tailLen != uuidBytes.length - 28L) {
            return null;
        }
        byte[] expect = md5(uuidBytes, 28, uuidBytes.length - 28, "androiduuid");
        if (!Arrays.equals(expect, Arrays.copyOfRange(uuidBytes, 12, 28))) {
            return null;
        }
        return new String(uuidBytes, 28, (int) sLen, StandardCharsets.UTF_8);
    }

    public static byte[] retargetDeviceId(byte[] hq, String newUuid) throws IOException {
        checkHq(hq);
        if (newUuid == null || newUuid.isEmpty()) {
            return hq;
        }
        int[] span = locateField3Span(hq);
        if (span == null) {
            return hq;
        }
        byte[] uuidUtf = newUuid.getBytes(StandardCharsets.UTF_8);
        ByteArrayOutputStream payload = new ByteArrayOutputStream();
        payload.write(hq, 28, span[0] - 28);
        payload.write(26); // tag (3 << 3) | 2
        writeVarint(payload, uuidUtf.length);
        payload.write(uuidUtf);
        payload.write(hq, span[1], hq.length - span[1]);
        byte[] pBytes = payload.toByteArray();

        byte[] out = new byte[28 + pBytes.length];
        System.arraycopy(hq, 0, out, 0, 8);
        putU32(out, 8, pBytes.length);
        System.arraycopy(md5(pBytes, 0, pBytes.length, domainForMagic(hq)), 0, out, 12, 16);
        System.arraycopy(pBytes, 0, out, 28, pBytes.length);
        checkHq(out);
        return out;
    }

    public static boolean isSafeRelativeSaveName(String name) {
        if (name == null || name.isEmpty() || name.startsWith("/") || name.contains("..") || name.contains("\\")) {
            return false;
        }
        if ("files/ew6_buff_state_v1.dat".equals(name)) {
            return true;
        }
        if (name.equals(TXN_DIR) || name.startsWith(TXN_DIR + "/")
                || name.equals(BACKUP_DIR) || name.startsWith(BACKUP_DIR + "/")
                || name.equals(BRIDGE_WORK_DIR) || name.startsWith(BRIDGE_WORK_DIR + "/")
                || name.endsWith(".tmp")) {
            return false;
        }
        return name.matches("[A-Za-z0-9_.-]{1,64}") && !name.startsWith(".");
    }

    static byte[] readAllBounded(InputStream in, long maxBytes) throws IOException {
        ByteArrayOutputStream baos = new ByteArrayOutputStream();
        byte[] buf = new byte[32768];
        int n;
        while ((n = in.read(buf)) != -1) {
            if (baos.size() + n > maxBytes) {
                throw new IOException("存档文件超出安全大小限制");
            }
            baos.write(buf, 0, n);
        }
        return baos.toByteArray();
    }

    public static Map<String, byte[]> parseIncomingArchive(byte[] rawBytes, String displayName) throws IOException {
        if (rawBytes == null || rawBytes.length < 2) {
            throw new IOException("选择的存档文件为空");
        }
        // Content-based detection independent of filename:
        // 1. Raw headquarter.sav binary (YSAE or CWS1)
        if (rawBytes.length >= 28) {
            long magic = u32(rawBytes, 0);
            if (magic == STOCK_MAGIC || magic == CROWNLESS_MAGIC) {
                checkHq(rawBytes);
                LinkedHashMap<String, byte[]> single = new LinkedHashMap<>();
                single.put(HQ, rawBytes);
                return single;
            }
        }
        // 2. ZIP save package (PK\x03\x04)
        if (rawBytes.length >= 4 && u32(rawBytes, 0) == 0x04034b50L) {
            return parseZipSavePackage(rawBytes);
        }
        // 3. JSON save package ({ ... })
        int firstNonWs = 0;
        while (firstNonWs < rawBytes.length && Character.isWhitespace(rawBytes[firstNonWs] & 0xFF)) {
            firstNonWs++;
        }
        if (firstNonWs < rawBytes.length && rawBytes[firstNonWs] == '{') {
            return parseJsonSavePackage(new String(rawBytes, StandardCharsets.UTF_8));
        }
        throw new IOException("认不出这个存档文件，请选 Purgatory 12.5 或 ANANKE 导出的存档: " + displayName);
    }

    static Map<String, byte[]> parseZipSavePackage(byte[] zipBytes) throws IOException {
        LinkedHashMap<String, byte[]> out = new LinkedHashMap<>();
        long total = 0L;
        try (ZipInputStream zis = new ZipInputStream(new ByteArrayInputStream(zipBytes))) {
            ZipEntry entry;
            while ((entry = zis.getNextEntry()) != null) {
                if (entry.isDirectory()) {
                    continue;
                }
                String name = entry.getName();
                // Allow a single top-level readme text inside distributed archives without failing
                if (name.endsWith(".txt") || name.endsWith(".md")) {
                    readAllBounded(zis, 1024 * 1024);
                    continue;
                }
                if (out.size() >= MAX_ENTRIES) {
                    throw new IOException("存档压缩包条目过多");
                }
                if (!isSafeRelativeSaveName(name) || out.containsKey(name)) {
                    throw new IOException("存档压缩包内存在非法文件名: " + name);
                }
                byte[] data = readAllBounded(zis, MAX_FILE_BYTES);
                total += data.length;
                if (total > MAX_TOTAL_BYTES) {
                    throw new IOException("存档压缩包总大小超出 128 MB 限制");
                }
                out.put(name, data);
            }
        } catch (ZipException e) {
            throw new IOException("ZIP 存档包损坏，无法解析", e);
        }
        if (!out.containsKey(HQ)) {
            throw new IOException("存档包中缺少关键文件 headquarter.sav");
        }
        return out;
    }

    static Map<String, byte[]> parseJsonSavePackage(String jsonText) throws IOException {
        LinkedHashMap<String, byte[]> out = new LinkedHashMap<>();
        Object parsed;
        try {
            parsed = new MiniJsonParser(jsonText).parseValue();
        } catch (IllegalArgumentException e) {
            throw new IOException("JSON 存档格式解析失败: " + e.getMessage(), e);
        }
        if (!(parsed instanceof Map<?, ?>)) {
            throw new IOException("JSON 存档根节点必须是对象");
        }
        @SuppressWarnings("unchecked")
        Map<String, Object> root = (Map<String, Object>) parsed;
        Object hqB64 = root.get("headquarterBase64");
        if (hqB64 instanceof String) {
            out.put(HQ, Base64.getDecoder().decode(((String) hqB64).trim()));
        }
        Object filesObj = root.get("files");
        if (filesObj instanceof Map<?, ?>) {
            @SuppressWarnings("unchecked")
            Map<String, Object> files = (Map<String, Object>) filesObj;
            for (Map.Entry<String, Object> e : files.entrySet()) {
                String k = e.getKey();
                if (!isSafeRelativeSaveName(k)) {
                    throw new IOException("JSON 存档含非法文件名: " + k);
                }
                if (e.getValue() instanceof String) {
                    out.put(k, Base64.getDecoder().decode(((String) e.getValue()).trim()));
                }
            }
        }
        if (!out.containsKey(HQ)) {
            throw new IOException("JSON 存档缺少 headquarter.sav 数据");
        }
        return out;
    }

    static byte[] readFileBytes(File f, long maxBytes) throws IOException {
        if (f.length() > maxBytes) {
            throw new IOException("文件超出大小限制: " + f.getName());
        }
        try (FileInputStream fis = new FileInputStream(f)) {
            return readAllBounded(fis, maxBytes);
        }
    }

    static void writeFileSync(File target, byte[] data) throws IOException {
        File parent = target.getParentFile();
        if (parent != null && !parent.exists() && !parent.mkdirs()) {
            throw new IOException("无法创建目录: " + parent);
        }
        try (FileOutputStream fos = new FileOutputStream(target)) {
            fos.write(data);
            fos.getFD().sync();
        }
    }

    static void deleteRecursive(File f) {
        if (f == null || !f.exists()) {
            return;
        }
        if (f.isDirectory()) {
            File[] children = f.listFiles();
            if (children != null) {
                for (File c : children) {
                    deleteRecursive(c);
                }
            }
        }
        f.delete();
    }

    static void moveReplace(File from, File to) throws IOException {
        File p = to.getParentFile();
        if (p != null && !p.exists() && !p.mkdirs()) {
            throw new IOException("无法创建父目录: " + p);
        }
        if (to.exists() && !to.delete()) {
            throw new IOException("无法替换目标文件: " + to.getName());
        }
        if (!from.renameTo(to)) {
            byte[] copy = readFileBytes(from, MAX_FILE_BYTES);
            writeFileSync(to, copy);
            from.delete();
        }
    }

    public static void recoverIfNeeded(File filesDir) throws IOException {
        File txnRoot = new File(filesDir, TXN_DIR);
        File staging = new File(txnRoot, "staging");
        File retired = new File(txnRoot, "retired");
        File active = new File(txnRoot, "active");
        deleteRecursive(staging);
        deleteRecursive(retired);
        if (!active.exists()) {
            return;
        }
        File indexFile = new File(active, "index.bin");
        File oldDir = new File(active, "old");
        if (!indexFile.isFile() || !oldDir.isDirectory()) {
            throw new IOException("未完成的存档事务记录损坏，请重试导出或联系支持");
        }
        List<String> names = new ArrayList<>();
        List<Boolean> existed = new ArrayList<>();
        try (DataInputStream dis = new DataInputStream(new FileInputStream(indexFile))) {
            if (dis.readInt() != TXN_MAGIC) {
                throw new IOException("事务索引魔数异常");
            }
            int count = dis.readInt();
            for (int i = 0; i < count; i++) {
                String name = dis.readUTF();
                boolean hadPrev = dis.readBoolean();
                if (hadPrev) {
                    byte[] h = new byte[32];
                    dis.readFully(h);
                }
                names.add(name);
                existed.add(hadPrev);
            }
        }
        for (int i = 0; i < names.size(); i++) {
            String name = names.get(i);
            File live = new File(filesDir, name);
            File saved = new File(oldDir, name);
            if (!existed.get(i)) {
                live.delete();
            } else if (saved.isFile()) {
                moveReplace(saved, live);
            }
        }
        deleteRecursive(active);
    }

    static synchronized String nextSnapshotFilename(String prefix) {
        snapshotSeq = (snapshotSeq + 1L) % 10000L;
        String ts = new SimpleDateFormat("yyyyMMdd_HHmmss_SSS", Locale.ROOT).format(new Date());
        return String.format(Locale.ROOT, "%s_%s_%04d.zip", prefix, ts, snapshotSeq);
    }

    static LinkedHashMap<String, byte[]> collectLiveSaveEntries(File filesDir) throws IOException {
        LinkedHashMap<String, byte[]> entries = new LinkedHashMap<>();
        File[] files = filesDir.listFiles();
        if (files != null) {
            Arrays.sort(files);
            for (File f : files) {
                if (!f.isFile()) continue;
                String nm = f.getName();
                if (DEVICE_BOUND_FILES.contains(nm) || TXN_DIR.equals(nm) || BACKUP_DIR.equals(nm) || BRIDGE_WORK_DIR.equals(nm)) {
                    continue;
                }
                if (isSafeRelativeSaveName(nm) && (nm.endsWith(".sav") || nm.endsWith(".bak")
                        || nm.endsWith(".cfg") || nm.endsWith(".dat") || nm.endsWith(".bin") || nm.equals(META_FILE))) {
                    entries.put(nm, readFileBytes(f, MAX_FILE_BYTES));
                }
            }
        }
        File nested = new File(filesDir, "files/ew6_buff_state_v1.dat");
        if (nested.isFile()) {
            entries.put("files/ew6_buff_state_v1.dat", readFileBytes(nested, MAX_FILE_BYTES));
        }
        return entries;
    }

    public static File createSnapshot(File filesDir, String prefix) throws IOException {
        File hqFile = new File(filesDir, HQ);
        if (!hqFile.isFile()) {
            return null;
        }
        checkHq(readFileBytes(hqFile, MAX_FILE_BYTES));
        LinkedHashMap<String, byte[]> entries = collectLiveSaveEntries(filesDir);
        if (!entries.containsKey(HQ)) {
            return null;
        }
        File backupDir = new File(filesDir, BACKUP_DIR);
        if (!backupDir.exists() && !backupDir.mkdirs()) {
            throw new IOException("无法创建存档备份目录");
        }
        String targetName = nextSnapshotFilename(prefix);
        File target = new File(backupDir, targetName);
        File tmp = File.createTempFile(prefix + "-", ".tmp", backupDir);
        try {
            StringBuilder manifest = new StringBuilder("ANANKE Save Snapshot (" + prefix + ")\n");
            for (String k : entries.keySet()) {
                manifest.append(k).append('\n');
            }
            try (FileOutputStream fos = new FileOutputStream(tmp);
                 ZipOutputStream zos = new ZipOutputStream(fos)) {
                for (Map.Entry<String, byte[]> e : entries.entrySet()) {
                    zos.putNextEntry(new ZipEntry(e.getKey()));
                    zos.write(e.getValue());
                    zos.closeEntry();
                }
                zos.putNextEntry(new ZipEntry("ananke_backup_manifest.txt"));
                zos.write(manifest.toString().getBytes(StandardCharsets.UTF_8));
                zos.closeEntry();
                zos.finish();
                zos.flush();
                fos.getFD().sync();
            }
            // Round-trip verify snapshot integrity before committing
            Map<String, byte[]> verified = parseZipSavePackage(readFileBytes(tmp, MAX_TOTAL_BYTES));
            checkHq(verified.get(HQ));
            moveReplace(tmp, target);
        } finally {
            if (tmp.exists()) {
                tmp.delete();
            }
        }
        File[] samePrefix = backupDir.listFiles((dir, name) -> name.startsWith(prefix + "_") && name.endsWith(".zip"));
        if (samePrefix != null && samePrefix.length > 10) {
            Arrays.sort(samePrefix, (a, b) -> a.getName().compareTo(b.getName()));
            for (int i = 0; i < samePrefix.length - 10; i++) {
                samePrefix[i].delete();
            }
        }
        return target;
    }

    public static boolean hasPreImportSnapshot(File filesDir) {
        if (filesDir == null || !filesDir.isDirectory()) {
            return false;
        }
        File backupDir = new File(filesDir, BACKUP_DIR);
        File[] list = backupDir.listFiles((dir, name) -> name.startsWith("pre_import_") && name.endsWith(".zip"));
        return list != null && list.length > 0;
    }

    static void retargetSaveEntries(File filesDir, Map<String, byte[]> parsed) throws IOException {
        byte[] hq = parsed.get(HQ);
        checkHq(hq);
        File localUuidFile = new File(filesDir, UUID_FILE);
        String localUuid = localUuidFile.isFile() ? readDeviceUuid(readFileBytes(localUuidFile, 4096)) : null;
        if (localUuid != null && !localUuid.isEmpty()) {
            parsed.put(HQ, retargetDeviceId(hq, localUuid));
            if (parsed.containsKey(HQ_BAK)) {
                byte[] bak = parsed.get(HQ_BAK);
                try {
                    checkHq(bak);
                    parsed.put(HQ_BAK, retargetDeviceId(bak, localUuid));
                } catch (IOException ignored) {
                    parsed.remove(HQ_BAK);
                }
            }
        }
        for (String bound : DEVICE_BOUND_FILES) {
            parsed.remove(bound);
        }
    }

    static void applyValidatedMapAtomic(File filesDir, Map<String, byte[]> parsed, Set<String> removed) throws IOException {
        File txnRoot = new File(filesDir, TXN_DIR);
        File staging = new File(txnRoot, "staging");
        File active = new File(txnRoot, "active");
        File retired = new File(txnRoot, "retired");
        deleteRecursive(staging);
        staging.mkdirs();

        File newDir = new File(staging, "new");
        File oldDir = new File(staging, "old");
        newDir.mkdirs();
        oldDir.mkdirs();

        TreeSet<String> touched = new TreeSet<>(parsed.keySet());
        touched.addAll(removed);

        try (FileOutputStream rawIdx = new FileOutputStream(new File(staging, "index.bin"));
             DataOutputStream idx = new DataOutputStream(rawIdx)) {
            idx.writeInt(TXN_MAGIC);
            idx.writeInt(touched.size());
            for (String rel : touched) {
                File live = new File(filesDir, rel);
                boolean had = live.isFile();
                idx.writeUTF(rel);
                idx.writeBoolean(had);
                if (had) {
                    idx.write(sha256(readFileBytes(live, MAX_FILE_BYTES)));
                }
                byte[] incomingBytes = parsed.get(rel);
                if (incomingBytes != null) {
                    writeFileSync(new File(newDir, rel), incomingBytes);
                }
            }
            idx.flush();
            rawIdx.getFD().sync();
        }

        if (!staging.renameTo(active)) {
            throw new IOException("无法提交存档事务目录");
        }
        File activeOldDir = new File(active, "old");
        File activeNewDir = new File(active, "new");

        try {
            int movedCount = 0;
            for (String rel : touched) {
                File live = new File(filesDir, rel);
                File oldCopy = new File(activeOldDir, rel);
                File newCopy = new File(activeNewDir, rel);
                if (live.isFile()) {
                    moveReplace(live, oldCopy);
                }
                if (newCopy.isFile()) {
                    moveReplace(newCopy, live);
                }
                movedCount++;
                if (faultAfterMoveCountForTest > 0 && movedCount >= faultAfterMoveCountForTest) {
                    throw new IOException("模拟写入中断以验证事务回滚");
                }
            }
            for (Map.Entry<String, byte[]> entry : parsed.entrySet()) {
                File live = new File(filesDir, entry.getKey());
                if (!live.isFile() || !Arrays.equals(sha256(entry.getValue()), sha256(readFileBytes(live, MAX_FILE_BYTES)))) {
                    throw new IOException("写入后校验失败: " + entry.getKey());
                }
            }
            if (!active.renameTo(retired)) {
                deleteRecursive(active);
            } else {
                deleteRecursive(retired);
            }
        } catch (IOException failure) {
            try {
                recoverIfNeeded(filesDir);
            } catch (IOException recErr) {
                failure.addSuppressed(recErr);
            }
            throw failure;
        }
    }

    public static String importAtomic(File filesDir, InputStream in, String displayName) throws IOException {
        if (!filesDir.exists() && !filesDir.mkdirs()) {
            throw new IOException("无法访问存档目录");
        }
        recoverIfNeeded(filesDir);
        byte[] rawBytes = readAllBounded(in, MAX_TOTAL_BYTES);
        Map<String, byte[]> parsed = parseIncomingArchive(rawBytes, displayName);
        String fmtLabel = detectSaveFormatLabel(parsed.get(HQ));
        retargetSaveEntries(filesDir, parsed);

        Set<String> removed = new LinkedHashSet<>();
        for (String sidecar : PROFILE_SIDECARS) {
            if (!parsed.containsKey(sidecar) && new File(filesDir, sidecar).isFile()) {
                removed.add(sidecar);
            }
        }

        File snapshot = createSnapshot(filesDir, "pre_import");
        try {
            applyValidatedMapAtomic(filesDir, parsed, removed);
        } catch (IOException failure) {
            if (snapshot != null && snapshot.exists()) {
                snapshot.delete();
            }
            throw failure;
        }

        int conquestCount = 0;
        int manualCount = 0;
        for (String name : parsed.keySet()) {
            if (name.startsWith("conquest") && name.endsWith(".sav")) conquestCount++;
            if (name.startsWith("mcs") && name.endsWith(".sav")) manualCount++;
        }
        return String.format(Locale.CHINA,
                "已安全导入 %s，共 %d 个文件（含总部档案，王国会战 %d 份 / 手动槽 %d 份）。",
                fmtLabel, parsed.size(), conquestCount, manualCount);
    }

    public static String restorePreImportSnapshot(File filesDir) throws IOException {
        if (filesDir == null || !filesDir.isDirectory()) {
            throw new IOException("存档目录不存在");
        }
        recoverIfNeeded(filesDir);
        File backupDir = new File(filesDir, BACKUP_DIR);
        File[] list = backupDir.listFiles((dir, name) -> name.startsWith("pre_import_") && name.endsWith(".zip"));
        if (list == null || list.length == 0) {
            throw new IOException("还没有可恢复的导入前备份，当前存档未作任何修改。");
        }
        Arrays.sort(list, (a, b) -> a.getName().compareTo(b.getName()));
        File latest = list[list.length - 1];
        Map<String, byte[]> snapshotEntries = parseZipSavePackage(readFileBytes(latest, MAX_TOTAL_BYTES));
        retargetSaveEntries(filesDir, snapshotEntries);

        Map<String, byte[]> currentLive = collectLiveSaveEntries(filesDir);
        Set<String> removed = new LinkedHashSet<>();
        for (String liveName : currentLive.keySet()) {
            if (!snapshotEntries.containsKey(liveName)) {
                removed.add(liveName);
            }
        }
        for (String sidecar : PROFILE_SIDECARS) {
            if (!snapshotEntries.containsKey(sidecar) && new File(filesDir, sidecar).isFile()) {
                removed.add(sidecar);
            }
        }

        createSnapshot(filesDir, "pre_restore");
        applyValidatedMapAtomic(filesDir, snapshotEntries, removed);
        latest.delete();
        return String.format(Locale.CHINA,
                "已恢复至最近一次导入前的存档备份（共恢复 %d 个文件），恢复前的当前存档也已自动备份。",
                snapshotEntries.size());
    }

    public static String readSummary(File filesDir) {
        if (filesDir == null || !filesDir.isDirectory()) {
            return "时间：尚未初始化存档\n战役进度：未开始\n资源：—\n已拥有将领：0 名";
        }
        File hqFile = new File(filesDir, HQ);
        if (!hqFile.isFile()) {
            return "时间：暂无本地存档\n战役进度：未开始（首次进入主界面后生成）\n资源：金币 0 · 徽章 0\n已拥有将领：0 名";
        }
        String timeStr = new SimpleDateFormat("yyyy-MM-dd HH:mm", Locale.CHINA).format(new Date(hqFile.lastModified()));
        boolean hqValid = false;
        String formatTag = "未知";
        try {
            byte[] hq = readFileBytes(hqFile, MAX_FILE_BYTES);
            checkHq(hq);
            hqValid = true;
            formatTag = u32(hq, 0) == CROWNLESS_MAGIC ? "CWS1" : "YSAE";
        } catch (IOException ignored) {}

        int conquestCount = 0;
        int manualCount = 0;
        File[] list = filesDir.listFiles();
        if (list != null) {
            for (File f : list) {
                if (!f.isFile()) continue;
                String nm = f.getName();
                if (nm.startsWith("conquest") && nm.endsWith(".sav")) conquestCount++;
                if (nm.matches("mcs[1-6]\\.sav")) manualCount++;
            }
        }

        String campaignStr = "已建档 (" + formatTag + (hqValid ? "" : " · 校验异常") + ") · 会战 " + conquestCount + " 份 / 手动槽 " + manualCount + "/6";
        String resourceStr = "总部文件 " + (hqFile.length() / 1024L + 1L) + " KB";
        String generalStr = "点击下方「提取存档」或「导入存档」管理完整档案";

        File metaFile = new File(filesDir, META_FILE);
        if (metaFile.isFile()) {
            try {
                Object parsed = new MiniJsonParser(new String(readFileBytes(metaFile, 1024 * 1024), StandardCharsets.UTF_8)).parseValue();
                if (parsed instanceof Map<?, ?>) {
                    @SuppressWarnings("unchecked")
                    Map<String, Object> m = (Map<String, Object>) parsed;
                    if (m.get("campaignProgress") instanceof String) {
                        campaignStr = (String) m.get("campaignProgress") + " · 会战 " + conquestCount + " / 手动 " + manualCount;
                    }
                    if (m.get("resources") instanceof String) {
                        resourceStr = (String) m.get("resources");
                    }
                    if (m.get("generalsSummary") instanceof String) {
                        generalStr = (String) m.get("generalsSummary");
                    }
                }
            } catch (Exception ignored) {}
        }
        return "时间：" + timeStr + "\n战役进度：" + campaignStr + "\n资源：" + resourceStr + "\n已拥有将领：" + generalStr;
    }

    public static int exportZip(File filesDir, OutputStream out) throws IOException {
        if (filesDir == null || !filesDir.isDirectory()) {
            throw new IOException("存档目录不存在");
        }
        File hqFile = new File(filesDir, HQ);
        if (!hqFile.isFile()) {
            throw new IOException("当前尚未生成总部存档 headquarter.sav，无法提取");
        }
        byte[] hqBytes = readFileBytes(hqFile, MAX_FILE_BYTES);
        checkHq(hqBytes);

        LinkedHashMap<String, byte[]> entries = collectLiveSaveEntries(filesDir);

        if (!entries.containsKey(META_FILE)) {
            String metaJson = "{\n"
                    + "  \"format\": \"ANANKE-SAVE-META-V1\",\n"
                    + "  \"exportedAt\": \"" + escapeJson(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.CHINA).format(new Date())) + "\",\n"
                    + "  \"versionName\": \"1.0.0\"\n"
                    + "}\n";
            entries.put(META_FILE, metaJson.getBytes(StandardCharsets.UTF_8));
        }

        try (ZipOutputStream zos = new ZipOutputStream(out)) {
            zos.setComment("ANANKE Save Archive v1");
            for (Map.Entry<String, byte[]> e : entries.entrySet()) {
                ZipEntry ze = new ZipEntry(e.getKey());
                zos.putNextEntry(ze);
                zos.write(e.getValue());
                zos.closeEntry();
            }
            zos.finish();
        }
        return entries.size();
    }

    static String escapeJson(String s) {
        return s.replace("\\", "\\\\").replace("\"", "\\\"");
    }

    /** Tiny self-contained JSON parser (zero external/Android org.json dependency). */
    static final class MiniJsonParser {
        private final String src;
        private int pos = 0;

        MiniJsonParser(String src) {
            this.src = src;
        }

        private void skipWs() {
            while (pos < src.length() && Character.isWhitespace(src.charAt(pos))) pos++;
        }

        Object parseValue() {
            skipWs();
            if (pos >= src.length()) throw new IllegalArgumentException("Unexpected EOF");
            char ch = src.charAt(pos);
            if (ch == '{') return parseObject();
            if (ch == '[') return parseArray();
            if (ch == '"') return parseString();
            if (ch == 't' && src.startsWith("true", pos)) { pos += 4; return Boolean.TRUE; }
            if (ch == 'f' && src.startsWith("false", pos)) { pos += 5; return Boolean.FALSE; }
            if (ch == 'n' && src.startsWith("null", pos)) { pos += 4; return null; }
            return parseNumber();
        }

        private Map<String, Object> parseObject() {
            pos++; // {
            LinkedHashMap<String, Object> map = new LinkedHashMap<>();
            skipWs();
            if (pos < src.length() && src.charAt(pos) == '}') { pos++; return map; }
            while (true) {
                skipWs();
                String key = parseString();
                skipWs();
                if (pos >= src.length() || src.charAt(pos) != ':') throw new IllegalArgumentException("Expected ':'");
                pos++;
                map.put(key, parseValue());
                skipWs();
                if (pos >= src.length()) throw new IllegalArgumentException("Unterminated object");
                char next = src.charAt(pos++);
                if (next == '}') break;
                if (next != ',') throw new IllegalArgumentException("Expected ',' or '}'");
            }
            return map;
        }

        private List<Object> parseArray() {
            pos++; // [
            ArrayList<Object> list = new ArrayList<>();
            skipWs();
            if (pos < src.length() && src.charAt(pos) == ']') { pos++; return list; }
            while (true) {
                list.add(parseValue());
                skipWs();
                if (pos >= src.length()) throw new IllegalArgumentException("Unterminated array");
                char next = src.charAt(pos++);
                if (next == ']') break;
                if (next != ',') throw new IllegalArgumentException("Expected ',' or ']'");
            }
            return list;
        }

        private String parseString() {
            skipWs();
            if (pos >= src.length() || src.charAt(pos) != '"') throw new IllegalArgumentException("Expected string");
            pos++;
            StringBuilder sb = new StringBuilder();
            while (pos < src.length()) {
                char c = src.charAt(pos++);
                if (c == '"') return sb.toString();
                if (c == '\\') {
                    if (pos >= src.length()) throw new IllegalArgumentException("Trailing backslash");
                    char esc = src.charAt(pos++);
                    switch (esc) {
                        case '"': sb.append('"'); break;
                        case '\\': sb.append('\\'); break;
                        case '/': sb.append('/'); break;
                        case 'b': sb.append('\b'); break;
                        case 'f': sb.append('\f'); break;
                        case 'n': sb.append('\n'); break;
                        case 'r': sb.append('\r'); break;
                        case 't': sb.append('\t'); break;
                        case 'u':
                            if (pos + 4 > src.length()) throw new IllegalArgumentException("Bad unicode escape");
                            sb.append((char) Integer.parseInt(src.substring(pos, pos + 4), 16));
                            pos += 4;
                            break;
                        default:
                            throw new IllegalArgumentException("Bad escape: " + esc);
                    }
                } else {
                    sb.append(c);
                }
            }
            throw new IllegalArgumentException("Unterminated string");
        }

        private Number parseNumber() {
            int start = pos;
            while (pos < src.length()) {
                char c = src.charAt(pos);
                if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E') pos++;
                else break;
            }
            String num = src.substring(start, pos);
            if (num.isEmpty()) throw new IllegalArgumentException("Invalid token at " + pos);
            return (num.contains(".") || num.contains("e") || num.contains("E"))
                    ? Double.parseDouble(num)
                    : Long.parseLong(num);
        }
    }
}
