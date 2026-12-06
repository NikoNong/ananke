package cn.lucian.ananke.installer;

import java.io.File;

/**
 * Host CLI driver that invokes the exact same AnankeGameAssembler logic used on Android
 * to produce a verified, installable ANANKE APK from stock Purgatory 12.5 and ANANKE Installer.
 */
public final class AnankeHostAssemblerMain {
    public static void main(String[] args) throws Exception {
        if (args.length != 7) {
            System.err.println(
                    "Usage: AnankeHostAssemblerMain <stockApk> <installerApk> <keystore> <alias> <storePass> <keyPass> <outputApk>");
            System.exit(2);
        }
        File stockApk = new File(args[0]);
        File installerApk = new File(args[1]);
        File keystore = new File(args[2]);
        String alias = args[3];
        char[] storePass = args[4].toCharArray();
        char[] keyPass = args[5].toCharArray();
        File outputApk = new File(args[6]);

        File scratchDir = new File(outputApk.getCanonicalFile().getParentFile(), "assembler_scratch");
        AnankeCertBinder.SignerIdentity identity =
                AnankeCertBinder.loadFromKeystore(keystore, alias, storePass, keyPass);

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
        System.out.println("PASS: Synthesized ANANKE APK -> " + outputApk.getCanonicalPath()
                + " (" + outputApk.length() + " B)");
    }

    private AnankeHostAssemblerMain() {}
}
