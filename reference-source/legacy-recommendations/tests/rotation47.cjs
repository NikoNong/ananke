const fs=require('fs'),path=require('path'),assert=require('assert');
const R=path.resolve(__dirname,'..'),D=JSON.parse(fs.readFileSync(path.join(R,'planner20_data.json'))),E=require('../planner20_core.js').create(D);
const s=JSON.parse(fs.readFileSync(process.argv[2])),key='3:107';assert(s.junlue===true&&s.ids.length>32);
const first=E.make(key,{cap:16,pool:'owned'},s),opt={cap:16,pool:'owned',rotation:true,previousIds:first.ids,rotationSource:s.fingerprint};
const next=E.make(key,opt,s);assert.equal(next.ids.length,16);assert(!next.ids.some(i=>first.ids.includes(i)));assert(next.ids.every(i=>s.ids.includes(i)));
const families=new Set(first.ids.map(id=>E.people.get(id).family));assert(next.ids.every(id=>!families.has(E.people.get(id).family)));
const locked=E.make(key,{...opt,locks:[first.ids[0]]},s);assert.equal(locked.ids[0],first.ids[0]);assert(locked.ids.slice(1).every(i=>!first.ids.includes(i)));
for(const bad of [{...s,junlue:false},{...s,recommendationOnly:true}])assert.throws(()=>E.make(key,{...opt,rulesMode:'junlue'},bad),/军略存档/);
assert.throws(()=>E.make(key,{...opt,rulesMode:'original'},s),/军略搭配/);
assert.throws(()=>E.make(key,opt,{...s,known:false}),/读取存档/);
assert.throws(()=>E.make(key,{...opt,pool:'ideal'},s),/已招募/);
for(const bad of [{...opt,previousIds:[]},{...opt,rotationSource:'wrong'},{...opt,previousIds:['1102']}])assert.throws(()=>E.make(key,bad,s),/存下一支编队/);
const none=E.make(key,{...opt,previousIds:s.ids,cap:32},s);assert.equal(none.ids.length,0);assert.equal(none.missingSeats,32);
let swaps=0;for(const row of next.rows){const candidates=E.replacements(next,row.id,s);assert(candidates.every(c=>!first.ids.includes(c.id)));if(candidates.length){const replaced=E.swap(next,row.id,candidates[0].id,s);assert(!replaced.ids.some(i=>first.ids.includes(i)));swaps++;break}}
assert(swaps);assert.throws(()=>E.replacements(next,next.ids[0],{...s,junlue:false}),/军略存档/);
for(const cap of [1,7,16,32,64,512]){const p=E.make(key,{cap,pool:'owned'},s);assert(p.rows.length<=cap);assert.equal(new Set(p.ids).size,p.ids.length)}
const normalOriginal=E.make(key,{cap:16,pool:'owned'},{...s,junlue:false});assert.deepEqual(normalOriginal.ids,E.make(key,{cap:16,pool:'owned',rulesMode:'original'},s).ids);assert(normalOriginal.ids.every(id=>s.ids.includes(id)));assert(normalOriginal.rows.every(r=>JSON.stringify(r.skills)===JSON.stringify(E.people.get(r.id).ratings48.original.skillNames)));
const before=JSON.stringify(s);E.make(key,opt,s);assert.equal(JSON.stringify(s),before);
const report={passed:true,rotation:true,lockedExceptions:true,sameNameVersionsExcluded:true,originalAndUnknownRejected:true,replacementChecked:true,insufficientRosterLeavesSeatsEmpty:true,originalSkillRulesVerified:true,seatRange1to512:true,androidTested:false};
fs.writeFileSync(path.join(__dirname,'rotation47_report.json'),JSON.stringify(report,null,2));console.log(JSON.stringify(report));
