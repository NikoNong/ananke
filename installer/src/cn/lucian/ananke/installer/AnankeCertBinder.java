package cn.lucian.ananke.installer;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.security.KeyPair;
import java.security.KeyPairGenerator;
import java.security.KeyStore;
import java.security.MessageDigest;
import java.security.PrivateKey;
import java.security.SecureRandom;
import java.security.Signature;
import java.security.cert.Certificate;
import java.security.cert.CertificateFactory;
import java.security.cert.X509Certificate;
import java.text.SimpleDateFormat;
import java.util.Arrays;
import java.util.Comparator;
import java.util.Date;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.TimeZone;
import java.util.TreeMap;
import javax.crypto.Cipher;
import javax.crypto.spec.IvParameterSpec;
import javax.crypto.spec.SecretKeySpec;
import org.bouncycastle.crypto.digests.Blake2bDigest;
import org.bouncycastle.math.ec.rfc8032.Ed25519;

/**
 * Bind ANANKE's local runtime index (runtime.gidx), guard binary (libew6guard.so),
 * and signer certificate envelope (unit_while.bin) to the active signing keypair.
 */
public final class AnankeCertBinder {
    public static final String RECORD = "assets/unit_while.bin";
    public static final String GUARD = "lib/arm64-v8a/libew6guard.so";
    public static final String INDEX = "assets/ew6guard/runtime.gidx";

    private static final byte[] SLOT = "PUF82_DEVICE_INDEX_PUBLIC_KEY___".getBytes(StandardCharsets.US_ASCII);
    private static final String ORIGINAL_CERT = "6bd00cb101c71c0287a64652dc8e1f53f0074e0c570368ea928060ac47cd9ab0";
    private static final String ENVELOPE_SHA = "b2ae7b09de1f44aefa1a6ef48bcb709326d3e8fefceba70654627d8bd42a8433";
    private static final char[] LOCAL_PASS = "***REMOVED***".toCharArray();
    private static final String LOCAL_ALIAS = "ananke_local";

    public static final class SignerIdentity {
        public final PrivateKey privateKey;
        public final X509Certificate certificate;

        public SignerIdentity(PrivateKey privateKey, X509Certificate certificate) {
            this.privateKey = privateKey;
            this.certificate = certificate;
        }
    }

    public static final class RuntimeIndex {
        private final byte[] header;
        private final TreeMap<String, byte[]> rows = new TreeMap<>(new Comparator<String>() {
            @Override
            public int compare(String a, String b) {
                byte[] left = a.getBytes(StandardCharsets.UTF_8);
                byte[] right = b.getBytes(StandardCharsets.UTF_8);
                int len = Math.min(left.length, right.length);
                for (int i = 0; i < len; i++) {
                    int diff = (left[i] & 0xff) - (right[i] & 0xff);
                    if (diff != 0) return diff;
                }
                return left.length - right.length;
            }
        });

        public RuntimeIndex(byte[] stockIndex) throws IOException {
            if (stockIndex.length < 120
                    || !new String(stockIndex, 0, 8, StandardCharsets.US_ASCII).equals("EW6GIDX1")
                    || u32(stockIndex, 40) != stockIndex.length - 112
                    || u32(stockIndex, 44) != 0) {
                throw new IOException("Stock runtime.gidx header mismatch");
            }
            this.header = Arrays.copyOf(stockIndex, 56);
            long count = u32(stockIndex, 12);
            if (count < 1 || count > 100000) {
                throw new IOException("Stock runtime.gidx row count out of range: " + count);
            }
            int at = 56;
            int limit = stockIndex.length - 64;
            for (int i = 0; i < count; i++) {
                if (at + 44 > limit) {
                    throw new IOException("Truncated runtime.gidx row at " + i);
                }
                int len = u16(stockIndex, at);
                int end = at + 44 + len;
                if (len <= 0 || end > limit) {
                    throw new IOException("Invalid runtime.gidx path length at " + i);
                }
                String path = new String(stockIndex, at + 44, len, StandardCharsets.UTF_8);
                if (rows.put(path, Arrays.copyOfRange(stockIndex, at, end)) != null) {
                    throw new IOException("Duplicate runtime.gidx path: " + path);
                }
                at = end;
            }
            if (at != limit || !rows.containsKey(GUARD) || !rows.containsKey(RECORD)) {
                throw new IOException("Incomplete runtime.gidx table");
            }
        }

        public void record(String path, byte[] data) throws IOException {
            if (INDEX.equals(path)) {
                return;
            }
            byte[] utf = path.getBytes(StandardCharsets.UTF_8);
            if (utf.length > 65535) {
                throw new IOException("Path exceeds uint16 limit: " + path);
            }
            boolean isSealed = isEw6Grd1(data);
            byte[] previous = rows.get(path);
            int flags = previous != null
                    ? u16(previous, 2)
                    : (path.startsWith("assets/") ? (isSealed ? 3 : 2) : 4);
            if (path.startsWith("assets/")) {
                flags = (flags & ~1) | (isSealed ? 1 : 0);
            }
            byte[] row = new byte[44 + utf.length];
            p16(row, 0, utf.length);
            p16(row, 2, flags);
            p32(row, 4, data.length);
            p32(row, 8, 0L);
            System.arraycopy(blake2b256(data), 0, row, 12, 32);
            System.arraycopy(utf, 0, row, 44, utf.length);
            rows.put(path, row);
        }

        public Map<String, byte[]> bind(byte[] guardTemplate, byte[] envelopeRecipe, PrivateKey key, X509Certificate cert)
                throws Exception {
            byte[] secret = key.getEncoded();
            byte[] seed = null;
            try {
                if (secret == null || secret.length < 32) {
                    throw new IOException("Signing private key encoding unavailable");
                }
                MessageDigest k = MessageDigest.getInstance("SHA-256");
                k.update("PUF82 local index signing v1\0".getBytes(StandardCharsets.US_ASCII));
                seed = k.digest(secret);

                byte[] publicKey = new byte[32];
                Ed25519.generatePublicKey(seed, 0, publicKey, 0);

                byte[] boundGuard = guardTemplate.clone();
                int slotPos = findSlot(boundGuard);
                System.arraycopy(publicKey, 0, boundGuard, slotPos, 32);

                byte[] boundRecord = buildRecord(envelopeRecipe, cert);

                record(GUARD, boundGuard);
                record(RECORD, boundRecord);

                if (rows.size() > 65535) {
                    throw new IOException("runtime.gidx exceeds 65535 entry cap: " + rows.size());
                }

                ByteArrayOutputStream bodyStream = new ByteArrayOutputStream();
                bodyStream.write(header);
                for (byte[] row : rows.values()) {
                    bodyStream.write(row);
                }
                byte[] body = bodyStream.toByteArray();
                long totalLen = body.length + 64L;
                p32(body, 12, rows.size());
                p32(body, 40, totalLen - 112L);
                p32(body, 44, 0L);

                byte[] sig = new byte[64];
                Ed25519.sign(seed, 0, body, 0, body.length, sig, 0);
                if (!Ed25519.verify(sig, 0, publicKey, 0, body, 0, body.length)) {
                    throw new IOException("PUF82 Ed25519 index signature self-check failed");
                }

                byte[] boundIndex = new byte[body.length + 64];
                System.arraycopy(body, 0, boundIndex, 0, body.length);
                System.arraycopy(sig, 0, boundIndex, body.length, 64);

                Map<String, byte[]> out = new LinkedHashMap<>();
                out.put(GUARD, boundGuard);
                out.put(RECORD, boundRecord);
                out.put(INDEX, boundIndex);
                return out;
            } finally {
                if (secret != null) Arrays.fill(secret, (byte) 0);
                if (seed != null) Arrays.fill(seed, (byte) 0);
            }
        }
    }

    public static boolean isEw6Grd1(byte[] data) {
        return data != null && data.length >= 8
                && data[0] == 'E' && data[1] == 'W' && data[2] == '6' && data[3] == 'G'
                && data[4] == 'R' && data[5] == 'D' && data[6] == '1' && data[7] == 0;
    }

    public static byte[] blake2b256(byte[] data) {
        Blake2bDigest d = new Blake2bDigest(256);
        d.update(data, 0, data.length);
        byte[] out = new byte[32];
        d.doFinal(out, 0);
        return out;
    }

    public static int findSlot(byte[] guard) throws IOException {
        int found = -1;
        for (int i = 0; i <= guard.length - SLOT.length; i++) {
            int j = 0;
            while (j < SLOT.length && guard[i + j] == SLOT[j]) {
                j++;
            }
            if (j == SLOT.length) {
                if (found != -1) {
                    throw new IOException("Duplicate PUF82 key slot in guard binary");
                }
                found = i;
            }
        }
        if (found < 0) {
            throw new IOException("Missing PUF82 key slot in guard binary");
        }
        return found;
    }

    public static byte[] buildRecord(byte[] recipe, X509Certificate cert) throws Exception {
        if (recipe == null || recipe.length != 184) {
            throw new IOException("Invalid certificate envelope recipe size");
        }
        byte[] original = Arrays.copyOfRange(recipe, 0, 136);
        byte[] material = Arrays.copyOfRange(recipe, 136, 184);
        try {
            String envSha = toHexLower(MessageDigest.getInstance("SHA-256").digest(original));
            if (!ENVELOPE_SHA.equals(envSha)) {
                throw new IOException("Certificate envelope template digest mismatch");
            }
            String oldCertHex = new String(
                    aesCbc(Arrays.copyOfRange(original, 56, 136), material, Cipher.DECRYPT_MODE),
                    StandardCharsets.US_ASCII);
            if (!ORIGINAL_CERT.equals(oldCertHex)) {
                throw new IOException("Stock envelope decrypted payload mismatch");
            }
            byte[] certShaAscii = toHexLower(MessageDigest.getInstance("SHA-256").digest(cert.getEncoded()))
                    .getBytes(StandardCharsets.US_ASCII);
            byte[] encrypted = aesCbc(certShaAscii, material, Cipher.ENCRYPT_MODE);
            byte[] result = Arrays.copyOf(original, 56 + encrypted.length);
            System.arraycopy(encrypted, 0, result, 56, encrypted.length);
            if (result.length != 136
                    || !Arrays.equals(aesCbc(encrypted, material, Cipher.DECRYPT_MODE), certShaAscii)) {
                throw new IOException("Certificate envelope round-trip verification failed");
            }
            return result;
        } finally {
            Arrays.fill(material, (byte) 0);
        }
    }

    private static byte[] aesCbc(byte[] data, byte[] material, int mode) throws Exception {
        Cipher c = Cipher.getInstance("AES/CBC/PKCS5Padding");
        c.init(mode, new SecretKeySpec(material, 0, 32, "AES"), new IvParameterSpec(material, 32, 16));
        return c.doFinal(data);
    }

    public static SignerIdentity loadFromKeystore(
            File keystoreFile, String alias, char[] storePass, char[] keyPass) throws Exception {
        KeyStore ks = KeyStore.getInstance(keystoreFile.getName().endsWith(".p12") ? "PKCS12" : "JKS");
        try (FileInputStream in = new FileInputStream(keystoreFile)) {
            ks.load(in, storePass);
        }
        PrivateKey key = (PrivateKey) ks.getKey(alias, keyPass);
        X509Certificate cert = (X509Certificate) ks.getCertificate(alias);
        if (key == null || cert == null) {
            throw new IOException("Missing alias '" + alias + "' in keystore " + keystoreFile);
        }
        return new SignerIdentity(key, cert);
    }

    public static SignerIdentity loadOrCreateLocalSigner(File p12File) throws Exception {
        if (p12File.isFile()) {
            try {
                return loadFromKeystore(p12File, LOCAL_ALIAS, LOCAL_PASS, LOCAL_PASS);
            } catch (Exception ignored) {
                p12File.delete();
            }
        }
        KeyPairGenerator kpg = KeyPairGenerator.getInstance("RSA");
        kpg.initialize(2048, new SecureRandom());
        KeyPair pair = kpg.generateKeyPair();
        X509Certificate cert = createSelfSignedRsaCert(pair);
        KeyStore ks = KeyStore.getInstance("PKCS12");
        ks.load(null, null);
        ks.setKeyEntry(LOCAL_ALIAS, pair.getPrivate(), LOCAL_PASS, new Certificate[] {cert});
        File parent = p12File.getParentFile();
        if (parent != null && !parent.exists()) {
            parent.mkdirs();
        }
        try (FileOutputStream out = new FileOutputStream(p12File)) {
            ks.store(out, LOCAL_PASS);
        }
        return new SignerIdentity(pair.getPrivate(), cert);
    }

    private static X509Certificate createSelfSignedRsaCert(KeyPair pair) throws Exception {
        // sha256WithRSAEncryption OID: 1.2.840.113549.1.1.11 + NULL
        byte[] algId = derSeq(new byte[] {
                0x06, 0x09, 0x2a, (byte) 0x86, 0x48, (byte) 0x86, (byte) 0xf7, 0x0d, 0x01, 0x01, 0x0b,
                0x05, 0x00
        });
        byte[] cnBytes = "ANANKE Local".getBytes(StandardCharsets.UTF_8);
        byte[] cnAttr = derSeq(concat(new byte[] {0x06, 0x03, 0x55, 0x04, 0x03}, derTag(0x0c, cnBytes)));
        byte[] rdn = derTag(0x31, cnAttr);
        byte[] name = derSeq(rdn);

        byte[] serialBytes = new BigInteger(63, new SecureRandom()).add(BigInteger.ONE).toByteArray();
        byte[] serial = derTag(0x02, serialBytes);
        byte[] version = derTag(0xa0, new byte[] {0x02, 0x01, 0x02});

        SimpleDateFormat fmt = new SimpleDateFormat("yyyyMMddHHmmss'Z'", Locale.US);
        fmt.setTimeZone(TimeZone.getTimeZone("UTC"));
        Date notBefore = new Date(System.currentTimeMillis() - 86400_000L);
        Date notAfter = new Date(notBefore.getTime() + 3650L * 86400_000L);
        byte[] validity = derSeq(concat(
                derTag(0x18, fmt.format(notBefore).getBytes(StandardCharsets.US_ASCII)),
                derTag(0x18, fmt.format(notAfter).getBytes(StandardCharsets.US_ASCII))
        ));
        byte[] spki = pair.getPublic().getEncoded();
        byte[] tbs = derSeq(concat(version, serial, algId, name, validity, name, spki));

        Signature signer = Signature.getInstance("SHA256withRSA");
        signer.initSign(pair.getPrivate());
        signer.update(tbs);
        byte[] sig = signer.sign();
        byte[] sigBitString = derTag(0x03, concat(new byte[] {0x00}, sig));
        byte[] derCert = derSeq(concat(tbs, algId, sigBitString));
        return (X509Certificate) CertificateFactory.getInstance("X.509")
                .generateCertificate(new ByteArrayInputStream(derCert));
    }

    private static byte[] derSeq(byte[] inner) {
        return derTag(0x30, inner);
    }

    private static byte[] derTag(int tag, byte[] inner) {
        int len = inner.length;
        byte[] lenBytes;
        if (len < 128) {
            lenBytes = new byte[] {(byte) len};
        } else if (len < 256) {
            lenBytes = new byte[] {(byte) 0x81, (byte) len};
        } else {
            lenBytes = new byte[] {(byte) 0x82, (byte) (len >> 8), (byte) len};
        }
        byte[] out = new byte[1 + lenBytes.length + len];
        out[0] = (byte) tag;
        System.arraycopy(lenBytes, 0, out, 1, lenBytes.length);
        System.arraycopy(inner, 0, out, 1 + lenBytes.length, len);
        return out;
    }

    private static byte[] concat(byte[]... parts) {
        int total = 0;
        for (byte[] p : parts) total += p.length;
        byte[] out = new byte[total];
        int at = 0;
        for (byte[] p : parts) {
            System.arraycopy(p, 0, out, at, p.length);
            at += p.length;
        }
        return out;
    }

    public static String toHexLower(byte[] bytes) {
        char[] hexChars = "0123456789abcdef".toCharArray();
        char[] out = new char[bytes.length * 2];
        for (int i = 0; i < bytes.length; i++) {
            int v = bytes[i] & 0xff;
            out[i * 2] = hexChars[v >>> 4];
            out[i * 2 + 1] = hexChars[v & 0x0f];
        }
        return new String(out);
    }

    static int u16(byte[] b, int p) {
        return (b[p] & 0xff) | ((b[p + 1] & 0xff) << 8);
    }

    static long u32(byte[] b, int p) {
        return ((long) u16(b, p)) | (((long) u16(b, p + 2)) << 16);
    }

    static void p16(byte[] b, int p, int v) {
        b[p] = (byte) v;
        b[p + 1] = (byte) (v >>> 8);
    }

    static void p32(byte[] b, int p, long v) {
        p16(b, p, (int) v);
        p16(b, p + 2, (int) (v >>> 16));
    }

    private AnankeCertBinder() {}
}
