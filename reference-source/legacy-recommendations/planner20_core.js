/* Pure offline country comparison, constrained roster planning and equipment accounting. */
const TTZLPlanner=(()=>{
'use strict';
const roles=['步兵','骑兵','射手','炮兵','海军'];
const uniq=a=>[...new Set(a)],num=n=>Number(n)||0;
function create(D){
 const people=new Map(D.people.map(p=>[p.id,p])),entries=new Map(D.entries.map(e=>[e.key,e])),modes=new Map(D.modes.map(m=>[m.id,m]));
 function entry(key){const e=entries.get(key);if(!e)throw Error('请选择有国家配置的征服');return e}
 function unitPool(e){const year=modes.get(e.mode).year;return D.countries[e.country].units.map(id=>D.units[id]).filter(u=>u.time!==2&&(!u.unlock||!modes.has(u.unlock)||modes.get(u.unlock).year<=year))}
 function units(e){const allowed=new Set(unitPool(e).map(u=>u.id)),figures=[e.leader,...e.thematic||[]].map(id=>people.get(id)).filter(Boolean);return e.highlights.filter(h=>allowed.has(h.id)).map(h=>({...D.units[h.id],...h})).sort((a,b)=>(b.rarity+(figures.some(p=>p.preferredUnits.includes(b.id))?2:0))-(a.rarity+(figures.some(p=>p.preferredUnits.includes(a.id))?2:0)))}
 function techs(e){return e.techHighlights.map(h=>({...D.tech[h.id],...h}))}
 // 2.3.7: what makes a country special in THIS conquest. count = how many countries of this conquest field the unit
 // (or a tech with the same effect); 1 = only this country, 2 = shared with one other. Units not yet available in
 // this conquest's year are excluded by units(). Strength compares the unit with its own subtype across the catalogue.
 const subtypeAvg={};{const acc={};for(const u of Object.values(D.units)){const k=u.subtype,v=u.attack+u.defense*1.2+u.hp/8;(acc[k]=acc[k]||[0,0]);acc[k][0]+=v;acc[k][1]++}for(const k in acc)subtypeAvg[k]=acc[k][0]/acc[k][1]}
 // 2.3.8 novelty: a country is worth recommending in the conquest where its kit (usable units + tech effects,
 // entry.family) FIRST appears. Later conquests where the same country has the same kit are pushed to the end.
 const order=[...D.modes].sort((a,b)=>a.year-b.year||a.id-b.id).map(m=>m.id),rank=new Map(order.map((id,i)=>[id,i]));
 const seenKit=new Map(),novelty=new Map();
 for(const e of [...D.entries].sort((a,b)=>rank.get(a.mode)-rank.get(b.mode))){
  const kits=seenKit.get(e.country)||new Map();
  if(!kits.size)novelty.set(e.key,{kind:'new'});
  else if(!kits.has(e.family))novelty.set(e.key,{kind:'changed'});
  else novelty.set(e.key,{kind:'same',first:kits.get(e.family)});
  if(!kits.has(e.family))kits.set(e.family,e.mode);seenKit.set(e.country,kits);
 }
 function fresh(e){return novelty.get(e.key)||{kind:'new'}}
 function tier(e){const n=fresh(e).kind,f=feature(e),has=f.units.length+f.techs.length>0;return n==='same'?3:!has?2:n==='new'?0:1}
 const featureCache=new Map();
 function feature(e){
  if(featureCache.has(e.key))return featureCache.get(e.key);
  const us=units(e),ts=techs(e);
  const own=us.filter(u=>u.count===1),rare=us.filter(u=>u.count===2);
  const ownT=ts.filter(t=>t.count===1),rareT=ts.filter(t=>t.count===2);
  const strength=u=>Math.max(0,Math.min(1.5,(u.attack+u.defense*1.2+u.hp/8)/(subtypeAvg[u.subtype]||1)-1));
  const kinds=new Set(own.map(u=>u.subtype)).size;
  const score=Math.min(own.length,5)*10+Math.min(rare.length,4)*3+own.slice(0,5).reduce((n,u)=>n+strength(u)*8+Math.min(u.quality,6),0)
   +Math.min(ownT.length,6)*6+Math.min(rareT.length,4)*2+kinds*3+e.fun*.1;
  const f={score:Math.round(score*10)/10,units:own,rareUnits:rare,techs:ownT,rareTechs:rareT};featureCache.set(e.key,f);return f;
 }
 function shortlist(mode,opt={}){
  let es=D.entries.filter(e=>e.mode===num(mode));const q=(opt.q||'').trim().toLowerCase(),all=es;
  if(q)es=es.filter(e=>[D.countries[e.country].name,...units(e).map(u=>u.name),...techs(e).map(t=>t.name+' '+t.description)].join(' ').toLowerCase().includes(q));
  if(opt.favorite)es=es.filter(e=>(opt.favorites||[]).includes(e.key));
  if(opt.unplayed)es=es.filter(e=>!(opt.played||[]).includes(e.key));
  es.sort((a,b)=>tier(a)-tier(b)||feature(b).score-feature(a).score||b.fun-a.fun||a.difficulty-b.difficulty||a.country-b.country);
  const out=[],groups=new Map();for(const e of es){if(!opt.all&&groups.has(e.family)){groups.get(e.family).alternatives.push(e.key);continue}const v={...e,alternatives:[],countryName:D.countries[e.country].name,fresh:fresh(e)};groups.set(e.family,v);out.push(v)}
  return {rows:out,total:all.length,matching:es.length};
 }
 function emphasis(e,opt={}){
  const w={'步兵':1.05,'骑兵':1.05,'射手':.8,'炮兵':.55,'海军':.18};
  for(const u of units(e).slice(0,7))w[u.subtype]+=.24+Math.min(4,u.rarity)*.1;
  // Tech's Army is its own infantry/cavalry/archer/artillery/navy enumeration.
  for(const t of techs(e).slice(0,7)){const r=roles[t.army-1];if(r)w[r]+=.24}
  const tasks={rush:{'骑兵':2,'射手':.4},siege:{'炮兵':1.8,'步兵':.4},naval:{'海军':2.8},hold:{'步兵':1.8,'射手':.5}};
  for(const [r,n]of Object.entries(tasks[opt.objective]||{}))w[r]+=n;
  if(!unitPool(e).some(u=>u.role==='海军'))w['海军']=0;
  if(!unitPool(e).some(u=>u.subtype==='炮兵'))w['炮兵']=0;
  const sum=Object.values(w).reduce((a,b)=>a+b,0);for(const r of roles)w[r]/=sum;return w;
 }
 function assignment(p,e,opt={}){
  const pool=units(e);let best=null,score=-Infinity;
  for(const u of pool){if(u.role!==p.role)continue;
   let s=u.rarity*2+Math.min(u.quality,6)*.7+(u.subtype===p.subtype?7:-5);
   if(p.fit===u.id)s+=32;if(p.personalUnits.includes(u.id))s+=45;
   if(opt.stage==='early')s-=Math.max(0,u.city-1)*2+u.requires.length*1.5+u.material/1200;
   if(s>score){score=s;best=u}
  }
  return {unit:best,score:best?score:-8,role:best?best.subtype:p.subtype};
 }
 function rating(p,opt={},snapshot={}){return p.ratings48?.[opt.rulesMode||(snapshot.junlue===true?'junlue':'original')]||{score:p.power,skillNames:p.skillNames,components:p.skillNames,utility:{}}}
 function military50(opt,snapshot){return (opt.rulesMode||(snapshot.junlue===true?'junlue':'original'))==='junlue'}
 function candidate(p,e,opt,snapshot,as){
  const home=p.countries.includes(e.country),theme=(e.thematic||[]).includes(p.id),leader=p.id===e.leader;
  const r=rating(p,opt,snapshot),power=r.score;
  let score=power*.12+as.score*1.2+(home?22:0)+(theme?25:0)+(leader?16:0);
  if(opt.style==='home')score+=(home?55:0)+(theme?48:0);
  if(opt.style==='steady')score=power*.31+as.score*.6+(home?10:0)+(theme?10:0);
  if(snapshot.ids&&snapshot.ids.includes(p.id))score+=8;   // 2.3.7: among comparable picks, prefer generals you already have
  if(opt.pool==='owned'&&snapshot.generals){const g=snapshot.generals.find(g=>g.id===p.id);if(g)score+=Math.min(10,num(g.military))*.3+Math.min(30,num(g.title))*.12}
  const focus={siege:'攻城工程',hold:'守线支援',rush:'机动袭扰',naval:'持续补给'}[opt.objective];if(focus)score+=Math.min(3,r.utility?.[focus]||0)*4;
  return score;
 }
 function describe(p,e,as,opt={},snapshot={}){
  const why=[];if(as.unit&&p.personalUnits.includes(as.unit.id))why.push(p.personalName+'对'+as.unit.name+'有额外效果');
  else if(as.unit&&p.fit===as.unit.id)why.push('原配兵种是'+as.unit.name);
  if(p.id===e.leader)why.push('这个开局的国家领袖');else if(p.countries.includes(e.country))why.push('原包列为本国将领');else if((e.thematic||[]).includes(p.id))why.push('与这个国家的开局主题相合');
  const skill=rating(p,opt,snapshot).components.find(s=>s&&new RegExp(as.role==='射手'?'弓|射|弩':as.role==='炮兵'?'炮|工程|攻城':as.role==='骑兵'?'骑|冲锋|奇袭':as.role==='步兵'?'步兵|防御|反击|阵': '海|航|船').test(s));
  if(skill)why.push('技能「'+skill+'」配'+as.role);
  if(military50(opt,snapshot)&&p.militaryPersonal)why.push(p.militaryPersonal.name+'：'+(p.militaryPersonal.linkMode||'激活')+'独立特殊技能');
  if(!why.length)why.push('补'+as.role+'席位'+(as.unit?'，使用'+as.unit.name:''));
  return why.slice(0,2);
 }
 function rotationFilter(opt,snapshot){
  if(!opt.rotation)return ()=>true;
  if(opt.rulesMode==='original')throw Error('轮换挑战用于军略搭配');
  if(snapshot.known!==true||snapshot.junlue!==true||snapshot.recommendationOnly)throw Error('轮换挑战需要读取军略存档');
  if(opt.pool!=='owned')throw Error('轮换挑战只使用已招募将领');
  if(!Array.isArray(opt.previousIds)||!opt.previousIds.length||opt.previousIds.some(id=>!Number.isInteger(id)||id<=0)||!snapshot.fingerprint||opt.rotationSource!==snapshot.fingerprint)throw Error('先为当前军略存档存下一支编队，再开启轮换挑战');
  const previous=new Set(opt.previousIds),families=new Set(opt.previousIds.map(id=>people.get(id)?.family).filter(Boolean)),locks=new Set(opt.locks||[]);
  return p=>locks.has(p.id)||!previous.has(p.id)&&!families.has(p.family);
 }
 function make(key,opt={},snapshot={known:false,ids:[]}){
  const e=entry(key),requested=num(opt.cap||16),cap=snapshot.fixedSeats?Math.min(requested,snapshot.fixedSeats):requested;if(!Number.isInteger(cap)||cap<1||cap>512)throw Error('名额须在1～512之间');
  opt={pool:'owned',style:'special',locks:[],bans:[],rulesMode:snapshot.junlue===true?'junlue':'original',...opt};
  if(!['original','junlue'].includes(opt.rulesMode))throw Error('请选择原版或大修搭配');
  if(opt.pool==='owned'&&!snapshot.known)throw Error('先读取存档，才能按现有将领配队');
  const owned=new Set((snapshot.ids||[]).map(num)),bans=new Set(opt.bans.map(num));
  const rotationAllows=rotationFilter(opt,snapshot);
  const eligible=D.people.filter(p=>rotationAllows(p)&&!bans.has(p.id)&&(owned.has(p.id)||opt.pool==='ideal'&&!p.restricted&&(p.shop||p.museum||p.recordKind==='recruit')));
  const candidates=eligible.map(p=>{const as=assignment(p,e,opt);return {p,as,score:candidate(p,e,opt,snapshot,as)}});
  const byId=new Map(candidates.map(x=>[x.p.id,x])),locks=uniq(opt.locks.map(num));
  if(locks.length>cap)throw Error('锁定人数超过名额，请先解锁几人');
  for(const id of locks)if(!byId.has(id))throw Error('锁定的将领已不在可用名单，请刷新阵容');
  const selected=[],used=new Set(),families=new Set(),counts=Object.fromEntries(roles.map(r=>[r,0])),weights=emphasis(e,opt);
  function add(c){selected.push(c);used.add(c.p.id);families.add(c.p.family);counts[c.as.role]++}
  for(const id of locks){const c=byId.get(id);if(!opt.allowDuplicates&&families.has(c.p.family))throw Error('锁定了同名人物的不同版本');add(c)}
  // Construct one sequence, independent of the cap, so expansion retains the core.
  const limit=Math.max(cap,64);
  while(selected.length<limit){let best=null,bs=-Infinity;
   for(const c of candidates){if(used.has(c.p.id)||!opt.allowDuplicates&&families.has(c.p.family))continue;
    const deficit=(selected.length+1)*weights[c.as.role]-counts[c.as.role];
    let score=c.score+deficit*25;
    for(const coop of D.cooperations)if(coop.general_ids.includes(c.p.id)){const n=coop.general_ids.filter(id=>used.has(id)).length;if(n)score+=n*3}
    if(score>bs||score===bs&&c.p.id<best.p.id){bs=score;best=c}
   }
   if(!best)break;add(best);
  }
  const chosen=selected.slice(0,cap),ids=chosen.map(x=>x.p.id),finalCounts=Object.fromEntries(roles.map(r=>[r,0]));
  const rows=chosen.map((c,i)=>{finalCounts[c.as.role]++;return {core:!!(c.as.unit&&(c.p.personalUnits.includes(c.as.unit.id)||c.p.fit===c.as.unit.id))||c.p.countries.includes(e.country)||(e.thematic||[]).includes(c.p.id)||c.p.id===e.leader,id:c.p.id,name:c.p.name,role:c.as.role,unit:c.as.unit,owned:owned.has(c.p.id),locked:locks.includes(c.p.id),reason:describe(c.p,e,c.as,opt,snapshot),personalName:military50(opt,snapshot)&&c.p.militaryPersonal?c.p.militaryPersonal.name:c.p.personalName,gear:military50(opt,snapshot)&&c.p.militaryGear?c.p.militaryGear:c.p.gear,gearNames:military50(opt,snapshot)&&c.p.militaryGearNames?c.p.militaryGearNames:c.p.gearNames,position:i+1,cap:c.p.cap,skills:rating(c.p,opt,snapshot).skillNames}});
  const coops=D.cooperations.filter(c=>c.general_ids.some(id=>ids.includes(id))).map(c=>({...c,missing:c.general_ids.filter(id=>!ids.includes(id)),complete:c.general_ids.every(id=>ids.includes(id))}));
  return {key,cap,rows,ids,counts:finalCounts,missingSeats:cap-rows.length,eligible:eligible.length,missingRecruit:rows.filter(r=>!r.owned).map(r=>r.id),cooperations:coops,weights,pool:opt.pool,style:opt.style,source:snapshot.fingerprint||'',options:opt};
 }
 function replacements(plan,id,snapshot,role){
  const e=entry(plan.key),old=plan.rows.find(r=>r.id===id);if(!old)throw Error('队伍里没有这个人');
  const selected=new Set(plan.ids),owned=new Set(snapshot.ids||[]),families=new Set(plan.ids.filter(x=>x!==id).map(x=>people.get(x).family));
  const rotationAllows=rotationFilter(plan.options,snapshot);
  return D.people.filter(p=>rotationAllows(p)&&!selected.has(p.id)&&!plan.options.bans.includes(p.id)&&(owned.has(p.id)||plan.pool==='ideal'&&!p.restricted&&(p.shop||p.museum||p.recordKind==='recruit'))&&(plan.options.allowDuplicates||!families.has(p.family))).map(p=>{const as=assignment(p,e,plan.options);return {id:p.id,name:p.name,role:as.role,unit:as.unit,owned:owned.has(p.id),score:candidate(p,e,plan.options,snapshot,as),reason:describe(p,e,as,plan.options,snapshot)}}).filter(r=>r.role===(role||old.role)).sort((a,b)=>b.score-a.score||a.id-b.id).slice(0,24);
 }
 function swap(plan,oldId,newId,snapshot){
  if(plan.options.locks.includes(oldId))throw Error('先解锁这个席位再换人');
  if(!replacements(plan,oldId,snapshot,people.get(newId)?.subtype).some(p=>p.id===newId)){
   // An assignment may use another subtype than the person's default.
   const e=entry(plan.key),p=people.get(newId);if(!p||!replacements(plan,oldId,snapshot,assignment(p,e,plan.options).role).some(x=>x.id===newId))throw Error('替换人选已不可用');
  }
  const locks=plan.ids.map(id=>id===oldId?newId:id),p=make(plan.key,{...plan.options,locks},snapshot);p.options={...plan.options};for(const r of p.rows)r.locked=p.options.locks.includes(r.id);return p;
 }
 function equipment(plan,snapshot){
  if(!snapshot.known)return {known:false,items:[],shortage:0};
  const selected=new Set(plan.ids),available=new Map(Object.entries(snapshot.inventory||{}).map(([id,n])=>[num(id),num(n)])),wanted=new Map();
  for(const g of snapshot.generals||[])if(selected.has(g.id))for(const id of g.equipment||[])if(num(id)>0)available.set(num(id),(available.get(num(id))||0)+1);
  for(const row of plan.rows)for(const id of row.gear)wanted.set(id,(wanted.get(id)||0)+1);
  const items=[...wanted].map(([id,need])=>({id,name:D.gearNames[id]||String(id),need,available:available.get(id)||0,shortage:Math.max(0,need-(available.get(id)||0))})).sort((a,b)=>b.shortage-a.shortage||a.id-b.id);
  return {known:true,items,shortage:items.reduce((n,x)=>n+x.shortage,0),note:'只计算背包和本队现有装备'};
 }
 function exportText(plan){const e=entry(plan.key);return [modes.get(e.mode).name+' · '+D.countries[e.country].name,(plan.options.rulesMode==='junlue'?'大修搭配':'原版搭配')+' · '+plan.rows.length+'/'+plan.cap+'人 · '+(plan.pool==='owned'?'现有将领':'全图鉴')+(plan.options.rotation?' · 轮换挑战（锁定者例外，无属性加成）':''),...plan.rows.map(r=>r.position+'. '+r.name+' — '+(r.unit?r.unit.name:r.role)+(r.owned?'':' [待招募]')+'；'+r.reason.join('；'))].join('\n')}
 function seats(e,snapshot){
  if(snapshot&&snapshot.fixedSeats)return {n:snapshot.fixedSeats,source:"公开版新开征服总名额（含全部加成）"};
  // Explicit custom settings denote the final total, including bonuses.
  const q=snapshot&&snapshot.baseSeats;
  if(Number.isInteger(q)&&q>=1&&q<=512)return {n:q,source:'军略设置的总名额（含全部加成）'};
  return {n:e.seats,source:'原包这一开局的基础名额'};
 }
 function suggest(key,opt={},snapshot={known:false,ids:[]}){
  // 2.3.8: how many generals this country really needs (a rule of thumb, not a game rule).
  const p=make(key,{...opt,cap:64,locks:[],bans:opt.bans||[]},snapshot);let last=-1;p.rows.forEach((r,i)=>{if(r.core)last=i});
  const e=entry(key),f=feature(e),core=p.rows.filter(r=>r.core).length,own=f.units.length,rare=f.rareUnits.length;
  // two generals per unit type only this country fields, one per shared-rare type, the tied generals, and 4 generic slots (siege, navy, garrison, reserve)
  const n=Math.max(8,Math.min(64,own*2+rare+core+4));
  return {n,core,own,rare};
 }
 function appointments(key,live,unitId,opt={}){
  const e=entries.get(key),actual=D.units[num(unitId)],snapshot={known:true,ids:live.rows.filter(r=>(r.flags&2)===0).map(r=>r.id),junlue:live.junlue===true};
  const options={style:'special',pool:'owned',rulesMode:snapshot.junlue?'junlue':'original',...opt};
  return live.rows.filter(r=>(r.flags&3)===0).map(row=>{
   const p=people.get(row.definition)||people.get(row.id);if(!p)return null;
   let as=e?assignment(p,e,options):{unit:null,role:p.subtype,score:0};
   if(actual){if(p.role!==actual.role)return null;as={unit:actual,role:actual.subtype,score:(p.subtype===actual.subtype?7:-5)+(p.fit===actual.id?32:0)+(p.personalUnits.includes(actual.id)?45:0)};}
   if(options.role&&as.role!==options.role)return null;
   const score=e?candidate(p,e,options,snapshot,as):rating(p,options,snapshot).score*.12+as.score*1.2;
   const reason=e?describe(p,e,as,options,snapshot):as.unit?[p.fit===as.unit.id?'原配兵种是'+as.unit.name:'适合指挥'+as.unit.name]:['适合'+as.role+'部队'];
   return {id:row.id,definition:row.definition,name:p.name,role:as.role,unit:as.unit,score,reason,skills:rating(p,options,snapshot).skillNames};
  }).filter(Boolean).sort((a,b)=>b.score-a.score||a.id-b.id);
 }
 return {entry,shortlist,units,techs,feature,seats,fresh,suggest,unitPool,emphasis,make,replacements,swap,equipment,exportText,appointments,people,modes};
}
return {create,roles};
})();
if(typeof module!=='undefined'&&module.exports)module.exports=TTZLPlanner;
