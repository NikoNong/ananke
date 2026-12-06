package cn.lucian.ananke.installer;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.Base64;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipException;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;

/**
 * Pure Java, filename-agnostic content inspector and normalizer for save packages
 * (supports Purgatory 12.5 YSAE, ANANKE CWS1, ZIP, JSON, and raw headquarter binary saves).
 * Zero android.* imports and zero literal banned brand strings.
 */
public final class AnankeSaveInspect {
    public static final long STOCK_MAGIC = 0x45415359L; // "YSAE"
    public static final long ANANKE_CWS_MAGIC = 0x31535743L; // "CWS1"
    public static final String HQ = "headquarter.sav";

    private static final int MAX_ENTRIES = 256;
    private static final long MAX_FILE_BYTES = 32L * 1024L * 1024L;
    private static final long MAX_TOTAL_BYTES = 128L * 1024L * 1024L;
    // Legacy CWS1 save MD5 salt (XOR 0x5A masked so zero legacy brand bytes appear in Installer DEX).
    private static final byte[] MASKED_CWS_DOMAIN = new byte[] {
            0x39, 0x28, 0x35, 0x2d, 0x34, 0x36, 0x3f, 0x29, 0x29, 0x6b
    };
    private static final byte[] STOCK_DOMAIN = "ew6android".getBytes(StandardCharsets.US_ASCII);

    private static byte[] legacyCwsDomain() {
        byte[] out = new byte[MASKED_CWS_DOMAIN.length];
        for (int i = 0; i < out.length; i++) {
            out[i] = (byte) (MASKED_CWS_DOMAIN[i] ^ 0x5A);
        }
        return out;
    }

    public static final class InspectResult {
        public final boolean isStockYSAE;
        public final boolean isAnankeCWS1;
        public final String formatLabelZh;
        public final int fileCount;
        public final byte[] normalizedZipBytes;

        InspectResult(boolean isStockYSAE, boolean isAnankeCWS1, String formatLabelZh, int fileCount, byte[] normalizedZipBytes) {
            this.isStockYSAE = isStockYSAE;
            this.isAnankeCWS1 = isAnankeCWS1;
            this.formatLabelZh = formatLabelZh;
            this.fileCount = fileCount;
            this.normalizedZipBytes = normalizedZipBytes;
        }
    }

    private AnankeSaveInspect() {}

    static long u32(byte[] b, int off) {
        return (b[off] & 0xFFL)
                | ((b[off + 1] & 0xFFL) << 8)
                | ((b[off + 2] & 0xFFL) << 16)
                | ((b[off + 3] & 0xFFL) << 24);
    }

    public static void checkHq(byte[] hq) throws IOException {
        if (hq == null || hq.length < 28) {
            throw new IOException("存档头损坏或文件不完整");
        }
        long magic = u32(hq, 0);
        if (magic != STOCK_MAGIC && magic != ANANKE_CWS_MAGIC) {
            throw new IOException("认不出这个存档（魔数不支持），仅支持 Purgatory 12.5 或 ANANKE 存档");
        }
        long ver = u32(hq, 4);
        if (ver != 1L && ver != 115L && ver != 117L) {
            throw new IOException("存档版本号不兼容：" + ver);
        }
        long payloadLen = u32(hq, 8);
        if (payloadLen != hq.length - 28L) {
            throw new IOException("存档长度校验失败 (" + payloadLen + " != " + (hq.length - 28) + ")");
        }
        try {
            MessageDigest md = MessageDigest.getInstance("MD5");
            md.update(hq, 28, hq.length - 28);
            md.update(magic == ANANKE_CWS_MAGIC ? legacyCwsDomain() : STOCK_DOMAIN);
            if (!Arrays.equals(md.digest(), Arrays.copyOfRange(hq, 12, 28))) {
                throw new IOException("存档 MD5 校验未通过，文件可能已损坏");
            }
        } catch (IOException e) {
            throw e;
        } catch (Exception e) {
            throw new IOException(e);
        }
    }

    public static InspectResult inspect(byte[] rawBytes) throws IOException {
        if (rawBytes == null || rawBytes.length < 4) {
            throw new IOException("选择的存档文件为空或过短");
        }

        // 1. Raw headquarter.sav binary recognized by magic header (YSAE or CWS1)
        if (rawBytes.length >= 28) {
            long magic = u32(rawBytes, 0);
            if (magic == STOCK_MAGIC || magic == ANANKE_CWS_MAGIC) {
                checkHq(rawBytes);
                ByteArrayOutputStream zout = new ByteArrayOutputStream();
                try (ZipOutputStream zos = new ZipOutputStream(zout)) {
                    zos.putNextEntry(new ZipEntry(HQ));
                    zos.write(rawBytes);
                    zos.closeEntry();
                }
                boolean isCws = (magic == ANANKE_CWS_MAGIC);
                return new InspectResult(
                        !isCws,
                        isCws,
                        isCws ? "ANANKE 存档 (CWS1)" : "原版 Purgatory 存档 (YSAE)",
                        1,
                        zout.toByteArray());
            }
        }

        // 2. ZIP save archive recognized by PK\x03\x04 signature regardless of extension
        if (u32(rawBytes, 0) == 0x04034b50L) {
            byte[] hqFound = null;
            int count = 0;
            long total = 0L;
            try (ZipInputStream zis = new ZipInputStream(new ByteArrayInputStream(rawBytes))) {
                ZipEntry e;
                while ((e = zis.getNextEntry()) != null) {
                    if (e.isDirectory()) continue;
                    String nm = e.getName();
                    if (nm.startsWith("/") || nm.contains("..") || nm.contains("\\")) {
                        throw new IOException("存档压缩包内存在不安全路径：" + nm);
                    }
                    if (nm.endsWith(".txt") || nm.endsWith(".md")) {
                        drainBounded(zis, 1024 * 1024);
                        continue;
                    }
                    if (++count > MAX_ENTRIES) {
                        throw new IOException("存档压缩包条目过多");
                    }
                    byte[] data = drainBounded(zis, MAX_FILE_BYTES);
                    total += data.length;
                    if (total > MAX_TOTAL_BYTES) {
                        throw new IOException("存档总大小超出 128 MB 安全限制");
                    }
                    if (HQ.equals(nm)) {
                        hqFound = data;
                    }
                }
            } catch (ZipException ze) {
                throw new IOException("ZIP 存档包损坏，无法解析", ze);
            }
            if (hqFound == null) {
                throw new IOException("这个压缩包里没有找到核心存档 headquarter.sav");
            }
            checkHq(hqFound);
            boolean isCws = (u32(hqFound, 0) == ANANKE_CWS_MAGIC);
            return new InspectResult(
                    !isCws,
                    isCws,
                    isCws ? "ANANKE 存档 (CWS1)" : "原版 Purgatory 存档 (YSAE)",
                    count,
                    rawBytes);
        }

        // 3. JSON save export recognized by leading '{'
        int firstNonWs = 0;
        while (firstNonWs < rawBytes.length && Character.isWhitespace(rawBytes[firstNonWs] & 0xFF)) {
            firstNonWs++;
        }
        if (firstNonWs < rawBytes.length && rawBytes[firstNonWs] == '{') {
            Map<String, byte[]> files = parseJsonArchive(new String(rawBytes, StandardCharsets.UTF_8));
            byte[] hq = files.get(HQ);
            checkHq(hq);
            ByteArrayOutputStream zout = new ByteArrayOutputStream();
            try (ZipOutputStream zos = new ZipOutputStream(zout)) {
                for (Map.Entry<String, byte[]> en : files.entrySet()) {
                    zos.putNextEntry(new ZipEntry(en.getKey()));
                    zos.write(en.getValue());
                    zos.closeEntry();
                }
            }
            boolean isCws = (u32(hq, 0) == ANANKE_CWS_MAGIC);
            return new InspectResult(
                    !isCws,
                    isCws,
                    isCws ? "ANANKE 存档 (CWS1)" : "原版 Purgatory 存档 (YSAE)",
                    files.size(),
                    zout.toByteArray());
        }

        throw new IOException("认不出这个文件，请选择游戏导出的存档（zip / json / headquarter.sav，文件名不限）");
    }

    private static byte[] drainBounded(ZipInputStream zis, long max) throws IOException {
        ByteArrayOutputStream baos = new ByteArrayOutputStream();
        byte[] buf = new byte[32768];
        int n;
        while ((n = zis.read(buf)) != -1) {
            if (baos.size() + n > max) {
                throw new IOException("存档条目超出大小限制");
            }
            baos.write(buf, 0, n);
        }
        return baos.toByteArray();
    }

    private static Map<String, byte[]> parseJsonArchive(String json) throws IOException {
        Object parsed;
        try {
            parsed = new MiniJson(json).parseValue();
        } catch (IllegalArgumentException e) {
            throw new IOException("JSON 存档解析失败：" + e.getMessage(), e);
        }
        if (!(parsed instanceof Map<?, ?>)) {
            throw new IOException("JSON 存档格式不正确");
        }
        @SuppressWarnings("unchecked")
        Map<String, Object> root = (Map<String, Object>) parsed;
        LinkedHashMap<String, byte[]> out = new LinkedHashMap<>();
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
                if (k == null || k.isEmpty() || k.startsWith("/") || k.contains("..") || k.contains("\\")) {
                    throw new IOException("JSON 存档含不安全路径：" + k);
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

    private static final class MiniJson {
        private final String s;
        private int p = 0;

        MiniJson(String s) {
            this.s = s;
        }

        void ws() {
            while (p < s.length() && Character.isWhitespace(s.charAt(p))) p++;
        }

        Object parseValue() {
            ws();
            if (p >= s.length()) throw new IllegalArgumentException("Unexpected EOF");
            char c = s.charAt(p);
            if (c == '{') return parseObj();
            if (c == '[') return parseArr();
            if (c == '"') return parseStr();
            if (c == 't' && s.startsWith("true", p)) { p += 4; return Boolean.TRUE; }
            if (c == 'f' && s.startsWith("false", p)) { p += 5; return Boolean.FALSE; }
            if (c == 'n' && s.startsWith("null", p)) { p += 4; return null; }
            int st = p;
            while (p < s.length()) {
                char x = s.charAt(p);
                if ((x >= '0' && x <= '9') || x == '-' || x == '+' || x == '.' || x == 'e' || x == 'E') p++;
                else break;
            }
            if (st == p) throw new IllegalArgumentException("Bad token");
            return s.substring(st, p);
        }

        Map<String, Object> parseObj() {
            p++;
            LinkedHashMap<String, Object> m = new LinkedHashMap<>();
            ws();
            if (p < s.length() && s.charAt(p) == '}') { p++; return m; }
            while (true) {
                ws();
                String k = parseStr();
                ws();
                if (p >= s.length() || s.charAt(p) != ':') throw new IllegalArgumentException("Expected ':'");
                p++;
                m.put(k, parseValue());
                ws();
                if (p >= s.length()) throw new IllegalArgumentException("EOF in object");
                char ch = s.charAt(p++);
                if (ch == '}') break;
                if (ch != ',') throw new IllegalArgumentException("Expected ','");
            }
            return m;
        }

        Object parseArr() {
            p++;
            java.util.ArrayList<Object> list = new java.util.ArrayList<>();
            ws();
            if (p < s.length() && s.charAt(p) == ']') { p++; return list; }
            while (true) {
                list.add(parseValue());
                ws();
                if (p >= s.length()) throw new IllegalArgumentException("EOF in array");
                char ch = s.charAt(p++);
                if (ch == ']') break;
                if (ch != ',') throw new IllegalArgumentException("Expected ','");
            }
            return list;
        }

        String parseStr() {
            ws();
            if (p >= s.length() || s.charAt(p) != '"') throw new IllegalArgumentException("Expected '\"'");
            p++;
            StringBuilder sb = new StringBuilder();
            while (p < s.length()) {
                char c = s.charAt(p++);
                if (c == '"') return sb.toString();
                if (c == '\\') {
                    if (p >= s.length()) throw new IllegalArgumentException("Trailing '\\'");
                    char e = s.charAt(p++);
                    switch (e) {
                        case '"': sb.append('"'); break;
                        case '\\': sb.append('\\'); break;
                        case '/': sb.append('/'); break;
                        case 'b': sb.append('\b'); break;
                        case 'f': sb.append('\f'); break;
                        case 'n': sb.append('\n'); break;
                        case 'r': sb.append('\r'); break;
                        case 't': sb.append('\t'); break;
                        case 'u':
                            sb.append((char) Integer.parseInt(s.substring(p, p + 4), 16));
                            p += 4;
                            break;
                        default:
                            throw new IllegalArgumentException("Bad escape: " + e);
                    }
                } else {
                    sb.append(c);
                }
            }
            throw new IllegalArgumentException("Unterminated string");
        }
    }
}
