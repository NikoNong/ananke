package cn.lucian.ananke.installer;

import com.android.apksig.internal.util.ChainedDataSource;
import com.android.apksig.util.DataSource;
import com.android.apksig.util.DataSources;
import java.io.EOFException;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.zip.CRC32;
import java.util.zip.Deflater;
import java.util.zip.ZipEntry;

/**
 * Streaming ZIP writer and alignment-preserving stock-section splicer for ANANKE APKs.
 * Preserves 16 KiB alignment for native libraries and 4-byte alignment for stored assets.
 */
public final class AnankeZipAlignWriter {
    public static final class StockEntry {
        public final String name;
        public final byte[] cd;
        public final long offset;
        public final long size;
        public final long packed;
        public final int method;

        StockEntry(byte[] rawCd) throws IOException {
            this.cd = rawCd;
            this.name = new String(rawCd, 46, AnankeCertBinder.u16(rawCd, 28), StandardCharsets.UTF_8);
            this.offset = AnankeCertBinder.u32(rawCd, 42);
            this.size = AnankeCertBinder.u32(rawCd, 24);
            this.packed = AnankeCertBinder.u32(rawCd, 20);
            this.method = AnankeCertBinder.u16(rawCd, 10);
            if ((AnankeCertBinder.u16(rawCd, 8) & 1) != 0
                    || name.startsWith("/")
                    || name.indexOf('\0') >= 0
                    || Arrays.asList(name.split("/")).contains("..")) {
                throw new IOException("Corrupt stock ZIP entry: " + name);
            }
        }
    }

    public static final class StockArchive {
        public final List<StockEntry> entries = new ArrayList<>();
        public long directoryOffset;
    }

    public static final class StockSections {
        public final List<DataSource> parts = new ArrayList<>();
        public final List<byte[]> centralEntries = new ArrayList<>();
        public long totalBytes;

        private void alignModulo16K(long referenceOffset) {
            int zeros = (int) ((referenceOffset - totalBytes) & 16383L);
            if (zeros != 0) {
                parts.add(DataSources.asDataSource(ByteBuffer.allocate(zeros)));
                totalBytes += zeros;
            }
        }

        public StockSections(
                RandomAccessFile patchRaf,
                long patchBytes,
                RandomAccessFile stockRaf,
                StockArchive stock,
                Set<String> replacedPaths) throws IOException {
            parts.add(DataSources.asDataSource(patchRaf, 0L, patchBytes));
            totalBytes = patchBytes;

            List<StockEntry> physical = new ArrayList<>(stock.entries);
            Collections.sort(physical, new Comparator<StockEntry>() {
                @Override
                public int compare(StockEntry a, StockEntry b) {
                    return Long.compare(a.offset, b.offset);
                }
            });

            int first = 0;
            while (first < physical.size()) {
                StockEntry start = physical.get(first);
                if (replacedPaths.contains(start.name) || isApkSignatureFile(start.name)) {
                    first++;
                    continue;
                }
                alignModulo16K(start.offset);
                long delta = totalBytes - start.offset;
                int end = first;
                while (end < physical.size()) {
                    StockEntry entry = physical.get(end);
                    if (replacedPaths.contains(entry.name) || isApkSignatureFile(entry.name)) {
                        break;
                    }
                    AnankeCertBinder.p32(entry.cd, 42, entry.offset + delta);
                    centralEntries.add(entry.cd);
                    end++;
                }
                StockEntry last = physical.get(end - 1);
                byte[] localHeader = readExact(stockRaf.getChannel(), last.offset, 30);
                if (AnankeCertBinder.u32(localHeader, 0) != 0x04034b50L
                        || (AnankeCertBinder.u16(localHeader, 6) & 8) != 0) {
                    throw new IOException("Unsupported stock local header flags for " + last.name);
                }
                long limit = last.offset + 30L
                        + AnankeCertBinder.u16(localHeader, 26)
                        + AnankeCertBinder.u16(localHeader, 28)
                        + last.packed;
                if (limit > stock.directoryOffset
                        || (end < physical.size() && limit != physical.get(end).offset)) {
                    throw new IOException("Stock APK ZIP layout gap at " + last.name);
                }
                long runLength = limit - start.offset;
                parts.add(DataSources.asDataSource(stockRaf, start.offset, runLength));
                totalBytes += runLength;
                first = end;
            }
        }
    }

    public static StockArchive parseStockArchive(FileChannel ch) throws IOException {
        long fileSize = ch.size();
        int tailLen = (int) Math.min(fileSize, 65557L);
        byte[] tail = readExact(ch, fileSize - tailLen, tailLen);
        int eocdAt = -1;
        for (int p = tailLen - 22; p >= 0; p--) {
            if (AnankeCertBinder.u32(tail, p) == 0x06054b50L
                    && p + 22 + AnankeCertBinder.u16(tail, p + 20) == tailLen) {
                eocdAt = p;
                break;
            }
        }
        if (eocdAt < 0
                || AnankeCertBinder.u16(tail, eocdAt + 4) != 0
                || AnankeCertBinder.u16(tail, eocdAt + 6) != 0
                || AnankeCertBinder.u16(tail, eocdAt + 8) != AnankeCertBinder.u16(tail, eocdAt + 10)) {
            throw new IOException("Invalid stock APK EOCD");
        }
        StockArchive archive = new StockArchive();
        archive.directoryOffset = AnankeCertBinder.u32(tail, eocdAt + 16);
        long dirLen = AnankeCertBinder.u32(tail, eocdAt + 12);
        if (dirLen > 16L * 1024L * 1024L || archive.directoryOffset + dirLen != fileSize - tailLen + eocdAt) {
            throw new IOException("Stock APK central directory size mismatch");
        }
        byte[] cdBuf = readExact(ch, archive.directoryOffset, (int) dirLen);
        Set<String> seen = new HashSet<>();
        int count = AnankeCertBinder.u16(tail, eocdAt + 10);
        int pos = 0;
        for (int i = 0; i < count; i++) {
            if (pos + 46 > cdBuf.length || AnankeCertBinder.u32(cdBuf, pos) != 0x02014b50L) {
                throw new IOException("Corrupt stock central directory entry " + i);
            }
            int end = pos + 46
                    + AnankeCertBinder.u16(cdBuf, pos + 28)
                    + AnankeCertBinder.u16(cdBuf, pos + 30)
                    + AnankeCertBinder.u16(cdBuf, pos + 32);
            if (end > cdBuf.length) {
                throw new IOException("Truncated stock central directory entry " + i);
            }
            StockEntry e = new StockEntry(Arrays.copyOfRange(cdBuf, pos, end));
            if (!seen.add(e.name) || e.offset + 30L + e.packed > archive.directoryOffset) {
                throw new IOException("Invalid stock entry offset: " + e.name);
            }
            archive.entries.add(e);
            pos = end;
        }
        if (pos != cdBuf.length) {
            throw new IOException("Trailing bytes in stock central directory");
        }
        return archive;
    }

    public static boolean isApkSignatureFile(String name) {
        if (!name.startsWith("META-INF/")) {
            return false;
        }
        String n = name.substring(9).toUpperCase(Locale.ROOT);
        return n.indexOf('/') < 0
                && (n.equals("MANIFEST.MF")
                || n.endsWith(".SF")
                || n.endsWith(".RSA")
                || n.endsWith(".DSA")
                || n.endsWith(".EC")
                || n.startsWith("SIG-"));
    }

    public static boolean requiresStoredMedia(String name) {
        if (!name.startsWith("assets/")) {
            return false;
        }
        String n = name.toLowerCase(Locale.ROOT);
        return n.endsWith(".mp3") || n.endsWith(".ogg") || n.endsWith(".wav") || n.endsWith(".m4a")
                || n.endsWith(".aac") || n.endsWith(".flac") || n.endsWith(".amr") || n.endsWith(".3gp")
                || n.endsWith(".mp4") || n.endsWith(".webm") || n.endsWith(".mkv");
    }

    public static byte[] appendEntry(
            RandomAccessFile out, String name, byte[] data, boolean compress) throws IOException {
        byte[] utf = name.getBytes(StandardCharsets.UTF_8);
        long offset = out.getFilePointer();
        if (name.endsWith(".so") || "resources.arsc".equals(name) || requiresStoredMedia(name)
                || AnankeCertBinder.isEw6Grd1(data)) {
            compress = false;
        }
        int method = compress ? ZipEntry.DEFLATED : ZipEntry.STORED;
        int alignment = compress ? 1 : (name.endsWith(".so") ? 16384 : 4);
        int padding = (int) ((alignment - ((offset + 30L + utf.length) % alignment)) % alignment);
        if (padding > 0 && padding < 4) {
            padding += alignment;
        }
        byte[] extra = new byte[padding];
        if (padding >= 4) {
            AnankeCertBinder.p16(extra, 0, 0xd935);
            AnankeCertBinder.p16(extra, 2, padding - 4);
        }

        CRC32 crc = new CRC32();
        crc.update(data);
        byte[] local = new byte[30];
        AnankeCertBinder.p32(local, 0, 0x04034b50L);
        AnankeCertBinder.p16(local, 4, 20);
        AnankeCertBinder.p16(local, 6, 2048);
        AnankeCertBinder.p16(local, 8, method);
        AnankeCertBinder.p16(local, 12, 33);
        AnankeCertBinder.p32(local, 14, crc.getValue());
        AnankeCertBinder.p32(local, 18, data.length);
        AnankeCertBinder.p32(local, 22, data.length);
        AnankeCertBinder.p16(local, 26, utf.length);
        AnankeCertBinder.p16(local, 28, extra.length);
        out.write(local);
        out.write(utf);
        out.write(extra);

        long packed = data.length;
        if (compress) {
            long begin = out.getFilePointer();
            Deflater def = new Deflater(Deflater.BEST_SPEED, true);
            try {
                def.setInput(data);
                def.finish();
                byte[] chunk = new byte[65536];
                while (!def.finished()) {
                    int n = def.deflate(chunk);
                    if (n == 0 && def.finished()) {
                        break;
                    }
                    if (n <= 0) {
                        throw new IOException("Deflate compression failed for " + name);
                    }
                    out.write(chunk, 0, n);
                }
            } finally {
                def.end();
            }
            long end = out.getFilePointer();
            packed = end - begin;
            byte[] packedLe = new byte[4];
            AnankeCertBinder.p32(packedLe, 0, packed);
            out.seek(offset + 18L);
            out.write(packedLe);
            out.seek(end);
        } else {
            out.write(data);
        }

        byte[] cd = new byte[46 + utf.length];
        AnankeCertBinder.p32(cd, 0, 0x02014b50L);
        AnankeCertBinder.p16(cd, 4, 20);
        AnankeCertBinder.p16(cd, 6, 20);
        AnankeCertBinder.p16(cd, 8, 2048);
        AnankeCertBinder.p16(cd, 10, method);
        AnankeCertBinder.p16(cd, 14, 33);
        AnankeCertBinder.p32(cd, 16, crc.getValue());
        AnankeCertBinder.p32(cd, 20, packed);
        AnankeCertBinder.p32(cd, 24, data.length);
        AnankeCertBinder.p16(cd, 28, utf.length);
        AnankeCertBinder.p32(cd, 42, offset);
        System.arraycopy(utf, 0, cd, 46, utf.length);
        return cd;
    }

    public static ChainedDataSource finishAndChain(
            RandomAccessFile tailRaf,
            long patchBytes,
            List<byte[]> patchCentralEntries,
            StockSections stock) throws IOException {
        List<byte[]> allEntries = new ArrayList<>(patchCentralEntries);
        allEntries.addAll(stock.centralEntries);
        long cdStart = tailRaf.getFilePointer();
        for (byte[] entry : allEntries) {
            tailRaf.write(entry);
        }
        long cdSize = tailRaf.getFilePointer() - cdStart;
        if (stock.totalBytes + cdSize + 22L >= 0xffffffffL || allEntries.size() >= 65535) {
            throw new IOException("Resulting APK exceeds ZIP32 limits");
        }
        byte[] eocd = new byte[22];
        AnankeCertBinder.p32(eocd, 0, 0x06054b50L);
        AnankeCertBinder.p16(eocd, 8, allEntries.size());
        AnankeCertBinder.p16(eocd, 10, allEntries.size());
        AnankeCertBinder.p32(eocd, 12, cdSize);
        AnankeCertBinder.p32(eocd, 16, stock.totalBytes);
        tailRaf.write(eocd);

        stock.parts.add(DataSources.asDataSource(tailRaf, patchBytes, tailRaf.length() - patchBytes));
        return new ChainedDataSource(stock.parts.toArray(new DataSource[0]));
    }

    private static byte[] readExact(FileChannel ch, long pos, int len) throws IOException {
        if (len < 0 || pos < 0 || pos + len > ch.size()) {
            throw new IOException("Stock APK read out of bounds at " + pos);
        }
        byte[] buf = new byte[len];
        ByteBuffer bb = ByteBuffer.wrap(buf);
        while (bb.hasRemaining()) {
            int n = ch.read(bb, pos + bb.position());
            if (n <= 0) {
                throw new EOFException("Unexpected EOF reading stock APK");
            }
        }
        return buf;
    }

    private AnankeZipAlignWriter() {}
}
