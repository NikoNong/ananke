package cn.lucian.ttzl.patch;

/** UI messages only; all game object access stays on the selection scene thread. */
final class GeneralSearchBridge {
    private static boolean loaded;
    private static boolean load(){if(loaded)return true;try{System.loadLibrary("junluebridge");loaded=true;return true;}catch(LinkageError|SecurityException e){return false;}}
    static int[] snapshot(){try{return load()?nativeSnapshot():null;}catch(LinkageError e){return null;}}
    static synchronized int request(int epoch,boolean filter,int[] ids){try{return load()?nativeRequest(epoch,filter?1:0,ids):0;}catch(LinkageError e){return 0;}}
    private static native int[] nativeSnapshot();
    private static native int nativeRequest(int epoch,int mode,int[] ids);
}
