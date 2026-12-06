package cn.lucian.ananke.shared;

import java.util.*;
import org.json.*;

/** Search text is static catalogue data; availability comes from the live scene. */
public final class GeneralSearchIndex {
    public static final class Entry {
        public final int id,definition,flags;
        public final String name,title,role,unit,keys;
        public final java.util.List<String> countries=new java.util.ArrayList<>();
        public String initial(){return name.isEmpty()?"其他":name.substring(0,name.offsetByCodePoints(0,1));}
        Entry(int id,int definition,int flags,JSONObject p,JSONObject base){
            this.id=id;this.definition=definition;this.flags=flags;
            name=p.optString("name","将领 "+id);title=p.optString("title","");role=p.optString("role","");unit=p.optString("unit","");
            JSONArray cs=p.optJSONArray("countries");if(cs!=null)for(int i=0;i<cs.length();i++){String c=cs.optString(i);if(!c.isEmpty())countries.add(c);}
            keys=normalize(id+" "+definition+" "+p.optString("keys",name)+" "+base.optString("keys",""));
        }
        public boolean available(){return (flags&3)==0;}
        public String status(){return (flags&2)!=0?"未招募":(flags&1)!=0?"已任命":"可任命";}
    }
    private final JSONObject records;
    public GeneralSearchIndex(String json)throws JSONException{records=new JSONObject(json).getJSONObject("people");}
    public static String normalize(String s){return s.toLowerCase(Locale.ROOT).replaceAll("[\\s·•．.\\-]","");}
    public List<Entry> search(int[] snapshot,String query,String role,boolean availableOnly,boolean favoritesOnly,Set<Integer> favorites){
        List<Entry> result=new ArrayList<>();
        if(snapshot==null||snapshot.length<10||snapshot[9]<1||snapshot[9]>3||snapshot[8]<0||snapshot[8]>8192||snapshot.length!=10+snapshot[8]*3)return result;
        String q=normalize(query==null?"":query);Set<Integer> seen=new HashSet<>();
        for(int n=0;n<snapshot[8];n++){
            int i=10+n*3,id=snapshot[i],definition=snapshot[i+1],flags=snapshot[i+2];if(id<=0||!seen.add(id))continue;
            JSONObject base=records.optJSONObject(String.valueOf(id)),p=records.optJSONObject(String.valueOf(definition));
            if(base==null)base=new JSONObject();if(p==null)p=base;Entry e=new Entry(id,definition,flags,p,base);
            if(availableOnly&&!e.available()||favoritesOnly&&!favorites.contains(id)||role!=null&&!role.isEmpty()&&!role.equals(e.role)||!q.isEmpty()&&!e.keys.contains(q))continue;
            result.add(e);
        }
        // A stable sort keeps the original order within each group.
        Collections.sort(result,(a,b)->Boolean.compare(favorites.contains(b.id),favorites.contains(a.id)));
        return result;
    }
    public static int[] ids(Collection<Entry> entries){TreeSet<Integer> ids=new TreeSet<>();for(Entry e:entries)ids.add(e.id);int[] out=new int[ids.size()];int n=0;for(int id:ids)out[n++]=id;return out;}
}
