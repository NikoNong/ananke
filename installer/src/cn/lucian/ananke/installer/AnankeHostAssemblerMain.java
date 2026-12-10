package cn.lucian.ananke.installer;

import java.io.File;

/**
 * Host CLI driver that invokes the exact same AnankeGameAssembler logic used on Android
 * to produce a verified, installable ANANKE APK from stock Purgatory 12.9 and ANANKE Installer.
 * Keystore passphrase is read strictly from environment variable ANANKE_KS_PASS (never CLI args).
 */
public final class AnankeHostAssemblerMain {
    public static void main(String[] args) throws Exception {
        if (args.length != 5) {
            System.err.println(
                    "Usage: ANANKE_KS_PASS=... AnankeHostAssemblerMain <stockApk> <installerApk> <keystore> <alias> <outputApk>");
            System.exit(2);
        }
        String envPass = System.getenv("ANANKE_KS_PASS");
        if (envPass == null || envPass.isEmpty()) {
            throw new IllegalStateException("Environment variable ANANKE_KS_PASS is required for signing");
        }
        File stockApk = new File(args[0]);
        File installerApk = new File(args[1]);
        File keystore = new File(args[2]);
        String alias = args[3];
        File outputApk = new File(args[4]);

        char[] ksPass = envPass.toCharArray();
        File scratchDir = new File(outputApk.getCanonicalFile().getParentFile(), "assembler_scratch");
        AnankeCertBinder.SignerIdentity identity;
        try {
            identity = AnankeCertBinder.loadFromKeystore(keystore, alias, ksPass, ksPass);
        } finally {
            java.util.Arrays.fill(ksPass, '\0');
        }

        AnankeGameAssembler.assemble(
                stockApk,
                installerApk,
                scratchDir,
                outputApk,
                identity.privateKey,
                identity.certificate,
                new AnankeGameAssembler.ProgressListener() {
                    @Override
                    public void onStage(InstallProgressState.Stage stage, int done, int total, String message) {
                        System.out.println("[" + stage.percent + "%] " + message);
                    }
                });
        System.out.println("Synthesized ANANKE APK -> " + outputApk.getCanonicalPath()
                + " (" + outputApk.length() + " B)");
    }

    private AnankeHostAssemblerMain() {}
}
