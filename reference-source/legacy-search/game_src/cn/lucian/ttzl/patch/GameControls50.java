package cn.lucian.ttzl.patch;
import android.app.Activity;
import android.content.Intent;
import org.json.JSONObject;
final class GameControls50 {
    private static boolean loaded;
    static int[] command(){try{if(!loaded){System.loadLibrary("junluebridge");loaded=true;}return nativeCommand();}catch(LinkageError|SecurityException e){return null;}}
    static long rate(){try{if(!loaded){System.loadLibrary("junluebridge");loaded=true;}return nativeRate();}catch(LinkageError|SecurityException e){return 0;}}
    private static int countryPending;
    static boolean chooseCountry(int epoch,int mode,int id){try{if(!loaded){System.loadLibrary("junluebridge");loaded=true;}countryPending=nativeCountry(epoch,mode,id);return countryPending!=0;}catch(LinkageError|SecurityException e){return false;}}
    static void pollCountry(Activity a){if(countryPending==0)return;try{long s=nativeCountryStatus();if((int)(s>>>32)==countryPending){countryPending=0;if((int)s!=1)android.widget.Toast.makeText(a,"当前剧本无法选择这个国家，请重新打开推荐",android.widget.Toast.LENGTH_LONG).show();}}catch(LinkageError|SecurityException e){countryPending=0;}}
    static String context(int[] c){try{JSONObject o=new JSONObject();o.put("action",c[1]);o.put("mode",c[2]);o.put("country",c[3]);o.put("epoch",c[4]);o.put("unit",c[5]);o.put("battle",c[6]);return o.toString();}catch(Exception e){return "{}";}}
    static void open(Activity a,int[] c){if(c.length!=7)return;if(c[1]==9)PeopleJournal74.open(a,c[4]);else if(c[1]==8)CountryClaims69.open(a,c[2],c[3]);else if(c[1]==7)CampaignUi63.open(a);else if(c[1]==2)GeneralSearchUi.open(a,c[4]);else if(c[1]==5)GeneralRecommendation50.open(a,c);else if(c[1]==3)CountryRecommendation52.open(a,c);else if(c[1]==1||c[1]==4)RecommendationsPanel64.open(a,new Intent().putExtra("nativeContext50",context(c)));}
    private static native int[] nativeCommand();
    private static native long nativeRate();
    private static native int nativeCountry(int epoch,int mode,int id);
    private static native long nativeCountryStatus();
}
