package cn.lucian.ananke.installer;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.KeyFactory;
import java.security.KeyPair;
import java.security.KeyPairGenerator;
import java.security.MessageDigest;
import java.security.PrivateKey;
import java.security.SecureRandom;
import java.security.Signature;
import java.security.cert.CertificateFactory;
import java.security.cert.X509Certificate;
import java.security.spec.PKCS8EncodedKeySpec;
import java.util.Arrays;
import javax.crypto.AEADBadTagException;
import javax.crypto.Cipher;
import javax.crypto.SecretKeyFactory;
import javax.crypto.spec.GCMParameterSpec;
import javax.crypto.spec.PBEKeySpec;
import javax.crypto.spec.SecretKeySpec;

/**
 * Local ANANKE signing keypair management + PBKDF2-HMAC-SHA256 + AES-256-GCM encrypted backup/restore.
 * Migrates seamlessly from legacy ananke-local-signer.p12 if present. Pure Java (zero android.* imports).
 */
public final class AnankeSigningIdentity {
    static final byte[] BACKUP_MAGIC = "ANANKKEY".getBytes(StandardCharsets.US_ASCII);
    static final int BACKUP_VERSION = 1;
    static final int PBKDF2_ITERATIONS = 180_000;
    static final int SALT_BYTES = 16;
    static final int IV_BYTES = 12;

    static final String KEY_FILE = "key.pkcs8";
    static final String CERT_FILE = "cert.der";
    static final String VERSION_FILE = "version.txt";

    public static final class Restored {
        public final PrivateKey privateKey;
        public final X509Certificate certificate;
        public final byte[] pkcs8Bytes;
        public final byte[] certDerBytes;

        Restored(PrivateKey privateKey, X509Certificate certificate, byte[] pkcs8Bytes, byte[] certDerBytes) {
            this.privateKey = privateKey;
            this.certificate = certificate;
            this.pkcs8Bytes = pkcs8Bytes;
            this.certDerBytes = certDerBytes;
        }
    }

    public final PrivateKey privateKey;
    public final X509Certificate certificate;
    public final byte[] pkcs8Bytes;
    public final byte[] certDerBytes;

    AnankeSigningIdentity(PrivateKey privateKey, X509Certificate certificate, byte[] pkcs8Bytes, byte[] certDerBytes) {
        this.privateKey = privateKey;
        this.certificate = certificate;
        this.pkcs8Bytes = pkcs8Bytes;
        this.certDerBytes = certDerBytes;
    }

    public String certSha256Hex() throws GeneralSecurityException {
        return AnankeCertBinder.toHexLower(MessageDigest.getInstance("SHA-256").digest(certDerBytes));
    }

    public static AnankeSigningIdentity open(File identityDir, File legacyP12File, boolean allowCreate) throws Exception {
        File keyFile = new File(identityDir, KEY_FILE);
        File certFile = new File(identityDir, CERT_FILE);
        if (keyFile.isFile() && certFile.isFile()) {
            byte[] pkcs8 = readFile(keyFile, 65536);
            byte[] certDer = readFile(certFile, 65536);
            return buildValidatedIdentity(pkcs8, certDer);
        }
        if (legacyP12File != null && legacyP12File.isFile()) {
            AnankeCertBinder.SignerIdentity legacy = AnankeCertBinder.loadFromKeystore(
                    legacyP12File, "ananke_local", "***REMOVED***".toCharArray(), "***REMOVED***".toCharArray());
            byte[] pkcs8 = legacy.privateKey.getEncoded();
            byte[] certDer = legacy.certificate.getEncoded();
            Restored migrated = buildRestored(pkcs8, certDer);
            installBackup(identityDir, migrated);
            return new AnankeSigningIdentity(migrated.privateKey, migrated.certificate, migrated.pkcs8Bytes, migrated.certDerBytes);
        }
        if (!allowCreate) {
            throw new IOException(
                    "未找到本地更新签名。如果手机上已经装过 ANANKE，请先在「存档管理 -> 更新签名」中点击「恢复更新签名」导入之前的备份；"
                            + "若尚未安装游戏或打算卸载旧版重装，可先卸载旧版 ANANKE 后再生成。");
        }
        KeyPairGenerator kpg = KeyPairGenerator.getInstance("RSA");
        kpg.initialize(2048, new SecureRandom());
        KeyPair pair = kpg.generateKeyPair();
        X509Certificate cert = AnankeCertBinder.createSelfSignedRsaCert(pair);
        Restored fresh = new Restored(pair.getPrivate(), cert, pair.getPrivate().getEncoded(), cert.getEncoded());
        installBackup(identityDir, fresh);
        return new AnankeSigningIdentity(fresh.privateKey, fresh.certificate, fresh.pkcs8Bytes, fresh.certDerBytes);
    }

    public byte[] backup(char[] password) throws Exception {
        if (password == null || password.length < 8) {
            throw new IllegalArgumentException("备份密码长度不足");
        }
        byte[] pkgUtf = BaselineRegistry.TARGET_GAME_PACKAGE.getBytes(StandardCharsets.UTF_8);
        ByteArrayOutputStream plainStream = new ByteArrayOutputStream();
        try (DataOutputStream dos = new DataOutputStream(plainStream)) {
            dos.writeInt(pkgUtf.length);
            dos.write(pkgUtf);
            dos.writeInt(pkcs8Bytes.length);
            dos.write(pkcs8Bytes);
            dos.writeInt(certDerBytes.length);
            dos.write(certDerBytes);
            dos.flush();
        }
        byte[] plain = plainStream.toByteArray();
        byte[] salt = new byte[SALT_BYTES];
        byte[] iv = new byte[IV_BYTES];
        SecureRandom rng = new SecureRandom();
        rng.nextBytes(salt);
        rng.nextBytes(iv);
        byte[] derived = deriveAesKey(password, salt);
        try {
            Cipher c = Cipher.getInstance("AES/GCM/NoPadding");
            c.init(Cipher.ENCRYPT_MODE, new SecretKeySpec(derived, "AES"), new GCMParameterSpec(128, iv));
            c.updateAAD(BACKUP_MAGIC);
            byte[] cipher = c.doFinal(plain);

            ByteArrayOutputStream out = new ByteArrayOutputStream(BACKUP_MAGIC.length + 4 + SALT_BYTES + IV_BYTES + cipher.length);
            DataOutputStream header = new DataOutputStream(out);
            header.write(BACKUP_MAGIC);
            header.writeInt(BACKUP_VERSION);
            header.write(salt);
            header.write(iv);
            header.write(cipher);
            header.flush();
            return out.toByteArray();
        } finally {
            Arrays.fill(plain, (byte) 0);
            Arrays.fill(derived, (byte) 0);
        }
    }

    public static Restored decodeBackup(byte[] blob, char[] password) throws Exception {
        if (blob == null || blob.length < BACKUP_MAGIC.length + 4 + SALT_BYTES + IV_BYTES + 16) {
            throw new IOException("这不是有效的 ANANKE 更新签名备份文件");
        }
        for (int i = 0; i < BACKUP_MAGIC.length; i++) {
            if (blob[i] != BACKUP_MAGIC[i]) {
                throw new IOException("更新签名备份文件格式不正确（魔数不匹配）");
            }
        }
        DataInputStream dis = new DataInputStream(new ByteArrayInputStream(blob, BACKUP_MAGIC.length, blob.length - BACKUP_MAGIC.length));
        int version = dis.readInt();
        if (version != BACKUP_VERSION) {
            throw new IOException("不支持的签名备份版本：" + version + "，请更新 ANANKE Installer");
        }
        byte[] salt = new byte[SALT_BYTES];
        byte[] iv = new byte[IV_BYTES];
        dis.readFully(salt);
        dis.readFully(iv);
        int cipherOffset = BACKUP_MAGIC.length + 4 + SALT_BYTES + IV_BYTES;
        byte[] cipher = Arrays.copyOfRange(blob, cipherOffset, blob.length);
        byte[] derived = deriveAesKey(password, salt);
        byte[] plain = null;
        try {
            Cipher c = Cipher.getInstance("AES/GCM/NoPadding");
            c.init(Cipher.DECRYPT_MODE, new SecretKeySpec(derived, "AES"), new GCMParameterSpec(128, iv));
            c.updateAAD(BACKUP_MAGIC);
            plain = c.doFinal(cipher);

            DataInputStream pin = new DataInputStream(new ByteArrayInputStream(plain));
            int pkgLen = pin.readInt();
            if (pkgLen <= 0 || pkgLen > 256) {
                throw new IOException("签名备份内容损坏（包名长度异常）");
            }
            byte[] pkgBytes = new byte[pkgLen];
            pin.readFully(pkgBytes);
            String pkg = new String(pkgBytes, StandardCharsets.UTF_8);
            if (!BaselineRegistry.TARGET_GAME_PACKAGE.equals(pkg)) {
                throw new IOException("这份签名备份属于其他应用 (" + pkg + ")，不能用于 ANANKE");
            }
            int keyLen = pin.readInt();
            if (keyLen <= 0 || keyLen > 65536) {
                throw new IOException("签名备份私钥长度异常");
            }
            byte[] pkcs8 = new byte[keyLen];
            pin.readFully(pkcs8);
            int certLen = pin.readInt();
            if (certLen <= 0 || certLen > 65536) {
                throw new IOException("签名备份证书长度异常");
            }
            byte[] certDer = new byte[certLen];
            pin.readFully(certDer);
            if (pin.available() != 0) {
                throw new IOException("签名备份包含未预期尾部数据");
            }
            return buildRestored(pkcs8, certDer);
        } catch (AEADBadTagException bad) {
            throw new IOException("密码不对，或这份签名备份文件已损坏，更新签名未改动", bad);
        } finally {
            Arrays.fill(derived, (byte) 0);
            if (plain != null) Arrays.fill(plain, (byte) 0);
        }
    }

    public static void installBackup(File identityDir, Restored restored) throws IOException {
        if (!identityDir.exists() && !identityDir.mkdirs()) {
            throw new IOException("无法创建更新签名目录：" + identityDir);
        }
        writeAtomic(new File(identityDir, KEY_FILE), restored.pkcs8Bytes);
        writeAtomic(new File(identityDir, CERT_FILE), restored.certDerBytes);
    }

    public static void recordVersion(File identityDir, int versionCode) throws IOException {
        if (!identityDir.exists() && !identityDir.mkdirs()) {
            throw new IOException("无法创建更新签名目录");
        }
        writeAtomic(new File(identityDir, VERSION_FILE), Integer.toString(versionCode).getBytes(StandardCharsets.UTF_8));
    }

    private static byte[] deriveAesKey(char[] password, byte[] salt) throws Exception {
        PBEKeySpec spec = new PBEKeySpec(password, salt, PBKDF2_ITERATIONS, 256);
        try {
            SecretKeyFactory skf = SecretKeyFactory.getInstance("PBKDF2WithHmacSHA256");
            return skf.generateSecret(spec).getEncoded();
        } finally {
            spec.clearPassword();
        }
    }

    private static AnankeSigningIdentity buildValidatedIdentity(byte[] pkcs8, byte[] certDer) throws Exception {
        Restored r = buildRestored(pkcs8, certDer);
        return new AnankeSigningIdentity(r.privateKey, r.certificate, r.pkcs8Bytes, r.certDerBytes);
    }

    private static Restored buildRestored(byte[] pkcs8, byte[] certDer) throws Exception {
        PrivateKey key = KeyFactory.getInstance("RSA").generatePrivate(new PKCS8EncodedKeySpec(pkcs8));
        X509Certificate cert = (X509Certificate) CertificateFactory.getInstance("X.509")
                .generateCertificate(new ByteArrayInputStream(certDer));
        byte[] probe = "ANANKE_SIGNING_IDENTITY_PROBE".getBytes(StandardCharsets.US_ASCII);
        Signature s = Signature.getInstance("SHA256withRSA");
        s.initSign(key);
        s.update(probe);
        byte[] sig = s.sign();
        Signature v = Signature.getInstance("SHA256withRSA");
        v.initVerify(cert.getPublicKey());
        v.update(probe);
        if (!v.verify(sig)) {
            throw new IOException("私钥与签名证书不匹配");
        }
        return new Restored(key, cert, pkcs8.clone(), certDer.clone());
    }

    private static byte[] readFile(File f, int maxBytes) throws IOException {
        if (f.length() > maxBytes) {
            throw new IOException("签名文件大小异常：" + f.getName());
        }
        try (FileInputStream fis = new FileInputStream(f);
             ByteArrayOutputStream baos = new ByteArrayOutputStream()) {
            byte[] buf = new byte[8192];
            int n;
            while ((n = fis.read(buf)) != -1) {
                baos.write(buf, 0, n);
            }
            return baos.toByteArray();
        }
    }

    private static void writeAtomic(File target, byte[] data) throws IOException {
        File tmp = new File(target.getParentFile(), target.getName() + ".tmp." + System.nanoTime());
        try {
            try (FileOutputStream fos = new FileOutputStream(tmp)) {
                fos.write(data);
                fos.getFD().sync();
            }
            if (target.exists() && !target.delete()) {
                throw new IOException("无法替换文件：" + target.getName());
            }
            if (!tmp.renameTo(target)) {
                throw new IOException("无法提交文件：" + target.getName());
            }
        } finally {
            if (tmp.exists()) {
                tmp.delete();
            }
        }
    }

    private AnankeSigningIdentity() {
        this.privateKey = null;
        this.certificate = null;
        this.pkcs8Bytes = null;
        this.certDerBytes = null;
    }
}
