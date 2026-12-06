"""Offline JVM + planner regression. No Android phone or save writes."""
import hashlib,json,os,subprocess,tempfile
from pathlib import Path
R=Path(__file__).resolve().parents[1];W=R.parent
jar=R/'tests/deps/json-20240303.jar'
assert hashlib.sha256(jar.read_bytes()).hexdigest()=='3cf6cd6892e32e2b4c1c39e0f52f5248a2f5b37646fdfbb79a66b46b618414ed'
inputs=[W/'TTZL原版存档.zip',W/'TTZL军略存档.zip'];old={p:hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs}
env=dict(os.environ,LANG='C.UTF-8',LC_ALL='C.UTF-8')
with tempfile.TemporaryDirectory(prefix='ttzl47-') as name:
    out=Path(name);common=R/'common_src/cn/lucian/ttzl/shared'
    subprocess.run(['java','com.sun.tools.javac.Main','--release','8','-encoding','UTF-8','-cp',str(jar),'-d',str(out),str(common/'OwnedRoster.java'),str(common/'RecommendationContext.java'),str(R/'tests/Rotation47.java')],check=True,env=env)
    run=subprocess.run(['java','-cp',str(out)+':'+str(jar),'Rotation47',*map(str,inputs),str(out)],check=True,env=env,capture_output=True,text=True)
    report=json.loads(run.stdout);assert report['passed']
    roster=json.loads((out/'snapshot.json').read_text());reviewed={x['id'] for x in json.loads((R/'tests/ordinary47_audit.json').read_text())}
    assert set(map(str,roster['ids']))<=reviewed,'user-owned roster outside ordinary audit'
    subprocess.run(['node',str(R/'tests/rotation47.cjs'),str(out/'snapshot.json')],check=True,env=env)
    (R/'tests/rotation47_java_report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2))
assert all(hashlib.sha256(p.read_bytes()).hexdigest()==h for p,h in old.items())
print(json.dumps(report,ensure_ascii=False))
