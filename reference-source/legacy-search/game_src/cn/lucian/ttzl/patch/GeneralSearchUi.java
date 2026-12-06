package cn.lucian.ttzl.patch;
import android.app.*;
import android.content.*;
import android.graphics.Color;
import android.text.*;
import android.view.*;
import android.view.inputmethod.InputMethodManager;
import android.widget.*;
import cn.lucian.ttzl.shared.GeneralSearchIndex;
import java.io.*;
import java.util.*;

/** Search is opened by a fixed native button inside the current general list. */
final class GeneralSearchUi {
    private static GeneralSearchIndex catalogue;
    private static final WeakHashMap<Activity,Dialog> dialogs=new WeakHashMap<>();
    private static int dp(Activity a,int n){return GameTheme50.dp(a,n);}
    private static synchronized GeneralSearchIndex index(Activity a)throws Exception{if(catalogue==null)try(InputStream in=a.getAssets().open("workshop/general_search.json");ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] b=new byte[8192];for(int n;(n=in.read(b))!=-1;)out.write(b,0,n);catalogue=new GeneralSearchIndex(out.toString("UTF-8"));}return catalogue;}
    private static Spinner choices(Activity a,LinearLayout parent,List<String> labels){
        Spinner s=new GameSpinner64(a);s.setAdapter(new ArrayAdapter<>(a,android.R.layout.simple_spinner_dropdown_item,labels));parent.addView(s,new LinearLayout.LayoutParams(-1,dp(a,42)));return s;
    }
    static void hide(Activity a){Dialog d=dialogs.remove(a);if(d!=null)d.dismiss();}
    static void open(Activity a,int epoch){int[] s=GeneralSearchBridge.snapshot();if(s==null||s[0]!=epoch)return;hide(a);show(a,s);}
    private static void show(Activity a,int[] snapshot){
        final GeneralSearchIndex idx;try{idx=index(a);}catch(Exception e){Toast.makeText(a,"人物索引未载入",Toast.LENGTH_LONG).show();return;}
        int context=snapshot[9];Set<Integer> favorites=new HashSet<>();SharedPreferences prefs=a.getSharedPreferences("junlue-general-search",0);
        for(String id:prefs.getStringSet("favorites",Collections.emptySet()))try{favorites.add(Integer.parseInt(id));}catch(NumberFormatException ignored){}
        Dialog dialog=new GamePopup64(a,(context==3?"招募":context==2?"总部":"任命")+" · 查找将领");dialogs.put(a,dialog);
        LinearLayout root=new LinearLayout(a);root.setOrientation(1);root.setPadding(dp(a,12),dp(a,8),dp(a,12),dp(a,8));root.setBackgroundColor(Color.TRANSPARENT);
        int sw=a.getResources().getDisplayMetrics().widthPixels,sh=a.getResources().getDisplayMetrics().heightPixels;boolean landscape=sw>sh;
        LinearLayout body=new LinearLayout(a);body.setOrientation(landscape?0:1);root.addView(body,new LinearLayout.LayoutParams(-1,0,1));
        LinearLayout filters=new LinearLayout(a);filters.setOrientation(1);filters.setPadding(0,0,dp(a,12),0);ScrollView filterScroll=new ScrollView(a);filterScroll.setFillViewport(true);filterScroll.addView(filters);body.addView(filterScroll,landscape?new LinearLayout.LayoutParams(Math.min(dp(a,240),sw/3),-1):new LinearLayout.LayoutParams(-1,dp(a,192)));
        final EditText input;
        if(!cn.lucian.ttzl.shared.ReleaseEdition55.PUBLIC){input=new EditText(a);input.setTextSize(15);input.setSingleLine(true);input.setHint("姓名、称号、编号");input.setContentDescription("查找当前列表中的将领");filters.addView(input,new LinearLayout.LayoutParams(-1,dp(a,40)));}else input=null;
        List<GeneralSearchIndex.Entry> all=idx.search(snapshot,"","",false,false,favorites);
        java.text.Collator order=java.text.Collator.getInstance(Locale.CHINA);TreeSet<String> initialsSet=new TreeSet<>(order),countriesSet=new TreeSet<>(order);
        for(GeneralSearchIndex.Entry e:all){initialsSet.add(e.initial());countriesSet.addAll(e.countries);}
        List<String> initials=new ArrayList<>(),nations=new ArrayList<>();initials.add("全部姓名首字");initials.addAll(initialsSet);nations.add("全部所属国家");nations.addAll(countriesSet);
        Spinner initial=choices(a,filters,initials),nation=choices(a,filters,nations);initial.setContentDescription("按姓名首字定位");nation.setContentDescription("按所属国家筛选");
        Spinner roles=new GameSpinner64(a);String[] roleNames={"全部兵种","步兵","骑兵","远程","炮兵","海军"};ArrayAdapter<String> roleAdapter=new ArrayAdapter<String>(a,android.R.layout.simple_spinner_dropdown_item,roleNames){@Override public View getView(int p,View old,ViewGroup parent){View v=super.getView(p,old,parent);GameTheme50.tree(v);return v;}@Override public View getDropDownView(int p,View old,ViewGroup parent){View v=super.getDropDownView(p,old,parent);v.setBackgroundColor(GameTheme50.PAPER);GameTheme50.tree(v);return v;}};roles.setAdapter(roleAdapter);filters.addView(roles,new LinearLayout.LayoutParams(-1,dp(a,38)));
        CheckBox available=new CheckBox(a),starred=new CheckBox(a);available.setText(context==3?"只看未招募":"只看可任命");starred.setText("常用将领");available.setTextSize(13);starred.setTextSize(13);filters.addView(available,new LinearLayout.LayoutParams(-1,dp(a,34)));filters.addView(starred,new LinearLayout.LayoutParams(-1,dp(a,34)));if(context==2)available.setVisibility(View.GONE);
        TextView count=new TextView(a);count.setTextSize(12);count.setPadding(dp(a,4),dp(a,8),0,0);filters.addView(count);
        FrameLayout results=new FrameLayout(a);body.addView(results,landscape?new LinearLayout.LayoutParams(0,-1,1):new LinearLayout.LayoutParams(-1,0,1));ListView list=new ListView(a);list.setDividerHeight(dp(a,1));results.addView(list,new FrameLayout.LayoutParams(-1,-1));TextView empty=new TextView(a);empty.setText("没有匹配的将领\n可更换首字、国家或取消筛选");empty.setGravity(Gravity.CENTER);results.addView(empty,new FrameLayout.LayoutParams(-1,-1));list.setEmptyView(empty);
        LinearLayout footer=new LinearLayout(a);footer.setPadding(0,dp(a,6),0,0);root.addView(footer,new LinearLayout.LayoutParams(-1,dp(a,48)));Button clear=new Button(a),back=new Button(a),apply=new Button(a);clear.setText("恢复全部");back.setText("返回");apply.setText("显示匹配");for(Button b:new Button[]{clear,back,apply}){b.setTextSize(13);LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-1,1);lp.setMargins(dp(a,3),0,dp(a,3),0);footer.addView(b,lp);}
        if(context==2){Button builds=new Button(a);builds.setText("人物列传");builds.setTextSize(13);footer.addView(builds,new LinearLayout.LayoutParams(0,-1,1));builds.setOnClickListener(v->{int[] now=GeneralSearchBridge.snapshot();if(now==null||now[0]!=snapshot[0]||now[9]!=2){Toast.makeText(a,"总部列表已变化，请重新打开",Toast.LENGTH_SHORT).show();return;}dialog.dismiss();PeopleJournal74.open(a,snapshot[0]);});}
        final ArrayList<GeneralSearchIndex.Entry> matches=new ArrayList<>();final Runnable[] redraw={null};
        BaseAdapter adapter=new BaseAdapter(){public int getCount(){return matches.size();}public Object getItem(int p){return matches.get(p);}public long getItemId(int p){return matches.get(p).id;}public View getView(int p,View old,ViewGroup parent){
            GeneralSearchIndex.Entry e=matches.get(p);LinearLayout row=new LinearLayout(a);row.setGravity(Gravity.CENTER_VERTICAL);row.setPadding(dp(a,8),dp(a,6),dp(a,4),dp(a,6));row.setMinimumHeight(dp(a,58));LinearLayout text=new LinearLayout(a);text.setOrientation(1);TextView name=new TextView(a);name.setText(e.name+(e.title.isEmpty()?"":" · "+e.title));name.setTextSize(15);text.addView(name);TextView detail=new TextView(a);String state=context==3?((e.flags&2)!=0?"未招募":"已招募"):context==2?"已招募":e.status();detail.setText(e.role+"  "+state+"  · "+e.id+(e.unit.isEmpty()?"":"  · "+e.unit));detail.setTextSize(11);text.addView(detail);row.addView(text,new LinearLayout.LayoutParams(0,-2,1));Button star=new Button(a);star.setText(favorites.contains(e.id)?"已常用":"常用");star.setTextSize(11);star.setFocusable(false);star.setFocusableInTouchMode(false);star.setContentDescription((favorites.contains(e.id)?"取消常用":"设为常用")+e.name);row.addView(star,new LinearLayout.LayoutParams(dp(a,62),dp(a,36)));star.setOnClickListener(v->{if(!favorites.add(e.id))favorites.remove(e.id);Set<String> values=new HashSet<>();for(int id:favorites)values.add(String.valueOf(id));prefs.edit().putStringSet("favorites",values).apply();if(redraw[0]!=null)redraw[0].run();});GameTheme50.tree(row);return row;}};list.setAdapter(adapter);
        Runnable draw=()->{String role=roles.getSelectedItemPosition()==0?"":roleNames[roles.getSelectedItemPosition()];matches.clear();for(GeneralSearchIndex.Entry e:idx.search(snapshot,input==null?"":input.getText().toString(),role,context==1&&available.isChecked(),starred.isChecked(),favorites))if((context!=3||!available.isChecked()||(e.flags&2)!=0)&&(initial.getSelectedItemPosition()==0||e.initial().equals(initials.get(initial.getSelectedItemPosition())))&&(nation.getSelectedItemPosition()==0||e.countries.contains(nations.get(nation.getSelectedItemPosition()))))matches.add(e);adapter.notifyDataSetChanged();count.setText("找到 "+matches.size()+" / "+snapshot[2]+" 位\n点名字定位到原列表");apply.setText("显示 "+matches.size()+" 位");};redraw[0]=draw;
        java.util.function.Consumer<int[]> select=ids->{if(GeneralSearchBridge.request(snapshot[0],true,ids)==0){Toast.makeText(a,"将领列表已变化，请重新打开查将",Toast.LENGTH_SHORT).show();return;}InputMethodManager ime=(InputMethodManager)a.getSystemService(Context.INPUT_METHOD_SERVICE);if(ime!=null)ime.hideSoftInputFromWindow(root.getWindowToken(),0);dialog.dismiss();};
        list.setOnItemClickListener((parent,v,p,id)->select.accept(new int[]{matches.get(p).id}));apply.setOnClickListener(v->select.accept(GeneralSearchIndex.ids(matches)));clear.setOnClickListener(v->{if(GeneralSearchBridge.request(snapshot[0],false,new int[0])==0)Toast.makeText(a,"将领列表已变化",Toast.LENGTH_SHORT).show();dialog.dismiss();});back.setOnClickListener(v->dialog.dismiss());
        if(input!=null)input.addTextChangedListener(new TextWatcher(){public void beforeTextChanged(CharSequence s,int start,int count,int after){}public void onTextChanged(CharSequence s,int start,int before,int count){draw.run();}public void afterTextChanged(Editable e){}});available.setOnCheckedChangeListener((b,v)->draw.run());starred.setOnCheckedChangeListener((b,v)->draw.run());roles.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){public void onItemSelected(AdapterView<?> p,View v,int n,long id){draw.run();}public void onNothingSelected(AdapterView<?> p){}});
        for(Spinner picker:new Spinner[]{initial,nation})picker.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){public void onItemSelected(AdapterView<?> p,View v,int n,long id){draw.run();}public void onNothingSelected(AdapterView<?> p){}});
        GameTheme50.tree(root);dialog.setContentView(root);dialog.setOnDismissListener(d->{if(dialogs.get(a)==dialog)dialogs.remove(a);});dialog.show();draw.run();
    }
}
