#!/usr/bin/env python3
"""Package separate role briefs and fixed Suno cards; snapshot available code."""
from pathlib import Path
import csv
import hashlib
import io
import json
import zipfile
import sys

VERIFY_PACKAGES = "--verify" in sys.argv

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT.parent
VIDEO = 'https://drive.google.com/file/d/1wNeA254Tzc25bBe11yEjRYO6XN0c7ZFx/view?usp=drive_link'
VIDEO_NAME = 'HnVideoEditor_2026_11_25_191802698.mp4'
ART = 'https://drive.google.com/file/d/1XYT7eAywuaaU83wvSSzN5YgvqVKggs-m/view'
def available_source(original, exported):
    path = Path(original)
    return path if path.is_dir() else ROOT.parent / 'reference-source' / exported

NATIVE = available_source('/dev/shm/cw-followup-1204/android/native-ui-build-final-1204-v4/project', 'native-project')
JAVA = available_source('/dev/shm/cw-followup-1204/android/successor-java2937-1204-final/java/overlay', 'installer-overlay')
LEGACY_GAME = available_source('/workspace/Crownless/FW/安卓工坊工程', 'legacy-search')
LEGACY_RECOMMENDATIONS = available_source('/workspace/Crownless/FW/安卓工坊工程', 'legacy-recommendations')

# Every list is ordered menu, map, battle, victory, defeat, transition.
# Values are deliberate per-track choices, not ranges or randomized defaults.
ERAS = [
 dict(key='epic',name='特洛伊',scene='Bronze Age Aegean ships beneath the walls of Troy',
      instruments='lyre, low reed flute, bowed strings, frame drums', keyname='D minor',
      titles=['海湾','航路','船营之战','凯歌','余烬','归航'],
      bpm=[72,60,112,96,56,64],voices=['M','I','M','X','F','FC'],
      diversity=['高','普通','普通','高','无','最大'],weird=[37,20,28,25,18,48],influence=[82,88,88,90,92,76]),
 dict(key='archaic',name='城邦',scene='an early Greek harbor and the rise of independent city states',
      instruments='plucked lyre, wooden flute, light hand drums, low strings',keyname='G major',
      titles=['港口','远行','边境','庆典','暮色','新岸'],
      bpm=[88,76,116,104,60,76],voices=['F','I','I','F','I','F'],
      diversity=['普通','高','普通','高','无','超强'],weird=[24,30,26,32,18,40],influence=[88,84,90,85,92,80]),
 dict(key='classical',name='希腊',scene='classical Greek acropolis, civic resolve and contested seas',
      instruments='lyre, double-reed wind, restrained strings, frame drums',keyname='D Dorian',
      titles=['卫城','群岛','战列','桂冠','长夜','盟誓'],
      bpm=[84,72,112,100,56,72],voices=['X','I','M','X','M','F'],
      diversity=['高','普通','高','普通','无','高'],weird=[30,24,33,22,18,28],influence=[88,90,86,92,94,88]),
 dict(key='hellenistic',name='希腊化',scene='Hellenistic port cities and expeditions across the eastern Mediterranean',
      instruments='plucked lute, lyre, reed flute, low strings, hand percussion',keyname='A minor',
      titles=['远方','商路','东征','归旗','落日','群星'],
      bpm=[80,68,120,108,60,80],voices=['FM','I','X','X','I','X'],
      diversity=['超强','高','超强','高','无','最大'],weird=[42,31,38,30,18,46],influence=[80,86,83,88,92,78]),
 dict(key='republic',name='共和国',scene='Roman Republican forum, citizens and departing legions',
      instruments='low brass, lyre, strings, deep field drums',keyname='D minor',
      titles=['广场','行省','军团','凯旋','残旗','渡河'],
      bpm=[88,76,112,104,56,76],voices=['M','I','M','M','I','M'],
      diversity=['普通','无','高','普通','无','高'],weird=[25,20,31,23,18,29],influence=[90,93,90,92,94,86]),
 dict(key='empire',name='罗马帝国',scene='imperial Roman city, aqueducts and distant frontiers',
      instruments='warm strings, rounded brass, plucked lyre, restrained timpani',keyname='C major',
      titles=['城墙与道路','疆域','鹰旗','荣光','碑铭','灯火'],
      bpm=[76,64,108,96,56,68],voices=['X','I','M','X','F','FC'],
      diversity=['高','普通','普通','高','无','超强'],weird=[32,24,28,30,18,38],influence=[85,90,89,87,92,82]),
 dict(key='crisis',name='帝国危机',scene='a Roman frontier fortress in rain during the third-century crisis',
      instruments='low strings, distant horns, dark reed flute, sparse deep drums',keyname='E minor',
      titles=['风雨边城','烽火','守望','复归','断垣','东西之间'],
      bpm=[68,56,116,88,52,60],voices=['M','I','M','M','F','X'],
      diversity=['高','无','高','普通','普通','超强'],weird=[31,18,34,25,22,40],influence=[88,94,86,90,92,82]),
 dict(key='late_roman',name='帝国晚期',scene='late Roman walls and frontier roads at the turning of an age',
      instruments='low strings, breathy flute, muted brass, measured frame drums',keyname='A minor',
      titles=['余晖','边境之路','城门','重整','远钟','新纪元'],
      bpm=[72,60,104,84,52,60],voices=['FM','I','M','X','F','X'],
      diversity=['高','普通','高','普通','无','超强'],weird=[32,23,32,25,18,40],influence=[86,90,87,90,92,82]),
]
USES = [
 ('menu','主菜单',180,'A restrained memorable theme for prolonged menu listening; no oversized climax.'),
 ('map','地图整备',180,'A spacious exploratory underscore with a sparse pulse and room for player thought.'),
 ('battle','战斗',180,'A clear driving pulse, tactical tension and controlled momentum; no constant wall of sound.'),
 ('victory','胜利',12,'One concise rising phrase, a resolved cadence and a clean natural tail.'),
 ('defeat','失败',12,'One quiet descending phrase and a dignified unresolved emotional color; no horror sting.'),
 ('transition','章节过渡',16,'A compact narrative arc from anticipation to a quiet resolved tail.'),
]
VOICES = {
 'I': ('纯音乐','不选','Instrumental only; no vocals, choir or humming.'),
 'M': ('男声吟唱','男声','Restrained adult male wordless chant, rounded low register, no spoken narration.'),
 'F': ('女声吟唱','女声','A clear adult female wordless vocal, restrained and warm, no spoken narration.'),
 'X': ('男女声合唱','不选','Balanced adult male and female choir, distinct voices in restrained harmony, no spoken narration.'),
 'FM': ('女声主唱与男女声合唱','女声','Adult female lead with a soft mixed adult choir answering, clear words, restrained delivery.'),
 'FC': ('女声与结尾童声插入','女声','Adult female wordless lead; only the final four seconds add a quiet child choir humming in unison, warm and peaceful.'),
}
EXCLUDE = 'EDM, trap, rap, dubstep, modern drum kit, electric guitar, spoken narration'
SUNG_MENU = {
 'hellenistic':'海风经过城门\n长路越过群山\n灯火沿着海岸\n归人望向故乡',
 'empire':'路通向远方\n灯照着城墙\n长河经过故土\n风记得归乡',
 'late_roman':'暮色落在城墙\n远路仍有人守望\n把灯留在窗前\n等天明照见故乡',
}

def dumped(obj):
    return json.dumps(obj,ensure_ascii=False,indent=2)+'\n'

def make_cards():
    rows=[]
    for era in ERAS:
        for j,(use,label,seconds,mood) in enumerate(USES):
            voice=era['voices'][j]
            voice_name,gender,voice_prompt=VOICES[voice]
            key='D major' if use=='victory' else 'A minor' if use=='defeat' else era['keyname']
            card={
                'id':f'{use}.{era["key"]}','era':era['name'],'purpose':label,
                'title':f'{era["name"]}·{era["titles"][j]}',
                'mode':'高级','model':'v6','instrumental':voice=='I',
                'vocalGenderUi':gender,'vocalArrangement':voice_name,
                'weirdness':era['weird'][j],'styleInfluence':era['influence'][j],
                'diversity':era['diversity'][j],'audioUpload':'无','voiceUpload':'无',
                'bpmTarget':era['bpm'][j],'keyTarget':key,'finalDurationSeconds':seconds,
                'timeSignature':'4/4','instruments':era['instruments'],
                'excludeStyles':EXCLUDE+(', vocals, choir, humming' if voice=='I' else ''),
                'downloadName':f'{use}_{era["key"]}',
                'outputStatus':'prompt-only-not-generated'
            }
            card['stylePrompt']=(
                f'Historical strategy game score for {era["scene"]}. '
                f'{era["bpm"][j]} BPM, 4/4, {key}. Instrumentation: {era["instruments"]}. '
                f'{mood} {voice_prompt} '
                f'Target duration: {seconds} seconds. '
                + ('Sustain a stable middle section with gentle variations for later loop editing. ' if seconds==180 else 'Begin the musical phrase immediately; finish with an editable natural tail. ')
                + 'Natural acoustic space, controlled dynamics, clean mix. No pop song structure or modern electronic beat.'
            )
            if voice=='I':
                lyrics=''
            elif use=='menu' and era['key'] in SUNG_MENU:
                lyric=SUNG_MENU[era['key']]
                lyrics=f'[Intro: instrumental]\n[Verse: clear Mandarin singing]\n{lyric}\n[Chorus: restrained mixed choir]\n{lyric}\n[Instrumental interlude]\n[Outro: soft wordless choir]\nAh — oh — ah'
            else:
                direction={'M':'low male wordless chant','F':'female wordless vocal','X':'mixed male and female wordless choir','FM':'female lead with mixed wordless choir','FC':'adult female wordless humming'}[voice]
                lyrics=f'[{direction}]\nAh — oh — ah\nOh — ah — oh'
                if voice=='FC':
                    lyrics+='\n[Final four seconds only: soft child choir humming, peaceful unison]\nMm — ah'
                lyrics+='\n[Instrumental tail]'
            card['lyricsPrompt']=lyrics
            assert len(card['stylePrompt'])<=1000
            rows.append(card)
    return rows

def card_text(card):
    yes='开' if card['instrumental'] else '关'
    lyrics=card['lyricsPrompt'] or '（保持空白；纯音乐开）'
    return f'''{card['title']}｜{card['purpose']}

界面参数：逐项填写以下固定值
模式：高级
模型：v6
纯音乐：{yes}
人声性别：{card['vocalGenderUi']}
奇异度：{card['weirdness']}%
风格影响：{card['styleInfluence']}%
多样性：{card['diversity']}
音频上传：无
声音上传：无
自动改写／个人品味改写：不用
歌曲标题：{card['title']}

「排除风格」输入框：
{card['excludeStyles']}

「歌词」输入框：
{lyrics}

「风格」输入框（整段复制）：
{card['stylePrompt']}

固定制作目标（已写入提示词，不是额外界面控件）
BPM：{card['bpmTarget']}
拍号：{card['timeSignature']}
调式：{card['keyTarget']}
人声安排：{card['vocalArrangement']}
配器：{card['instruments']}
成品时长：{card['finalDurationSeconds']}秒

生成一次，保留两版原始MP3：{card['downloadName']}_A.mp3、{card['downloadName']}_B.mp3。
模型输出的速度、人声和长度需试听核对；精确成品时长、循环与响度由 Codex 后期处理。
本卡是固定生成配方，尚未生成音频。
'''

def add_text(z,name,text):
    z.writestr(name,text.encode('utf-8'))

def zip_check(path):
    with zipfile.ZipFile(path) as z:
        if VERIFY_PACKAGES and z.testzip():raise RuntimeError('Archive check failed: '+str(path))
        return len(z.namelist())

def main():
    cards=make_cards()
    music=ROOT/'music'
    music.mkdir(exist_ok=True)
    (music/'suno_cards.json').write_text(dumped(cards))
    video={'url':VIDEO,'fileName':VIDEO_NAME,'pageTitleVerified':True,'fullVideoReviewedThisTurn':False,
           'artPack':ART,'supersedesEarlierUploadAsPrimaryReference':True}
    (ROOT/'evidence'/'ui-reference.json').write_text(dumped(video))

    common={
      '共同资料/完整制作规划.md':ROOT/'specs/完整制作规划.md',
      '共同资料/UI统一与王国会战.md':ROOT/'specs/UI统一与王国会战.md',
      '共同资料/王国会战读档保留.md':ROOT/'specs/王国会战读档保留.md',
      '共同资料/功能保留决定.json':ROOT/'migration/retention_decisions.json',
      '共同资料/已确认范围.md':ROOT/'specs/已确认范围.md',
      '共同资料/素材与接入规范.md':ROOT/'specs/素材与接入规范.md',
    }
    links=f'UI主要参考视频（用户最新确认）：\n{VIDEO}\n文件名：{VIDEO_NAME}\n\n配套AD美术素材包：\n{ART}\n\n前一份上传视频不替代这份新指定视频。\n'
    outputs=[]
    for role,name in [('Gemini','Gemini_史料任务包.zip'),('Grok','Grok_剧情美术UI任务包.zip')]:
        path=OUT/name
        with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
            z.write(ROOT/'specs/项目名称与品牌约定.md','00_项目名称与品牌约定.md')
            z.write(ROOT/'specs/开篇与界面保留补充.md','01_开篇与界面保留补充.md')
            z.write(ROOT/'specs/长期模组路线与引擎边界.md','02_长期模组路线与引擎边界.md')
            z.write(ROOT/'specs/原版更新兼容与自动适配方案.md','03_原版更新兼容与自动适配方案.md')
            z.write(ROOT/'specs/问题处理与兼容验证流程.md','04_问题处理与兼容验证流程.md')
            z.write(ROOT/'briefs'/f'给{role}.md','先读_任务书.md')
            for target,source in common.items():z.write(source,target)
            add_text(z,'参考视频与素材链接.txt',links)
            add_text(z,'交付文件结构.txt',
                     '按完整主线建立总表，再按章节分批制作。\n' +
                     ('交付：史料总表、各章事件与国家人物表、来源、争议、地图依据、历史美术核对。\n' if role=='Gemini' else
                      '交付：全篇剧情、美术总表、实际源文件与导出、兵模动作、每时代动态背景、全界面共享UI素材及视频逐页对照。\n')+
                     '先读本包任务书；无需上传其它角色的压缩包。\n')
        outputs.append((path,zip_check(path)))

    path=OUT/'Suno_固定参数与提示词.zip'
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        z.write(ROOT/'specs/项目名称与品牌约定.md','00_项目名称与品牌约定.md')
        z.write(ROOT/'specs/开篇与界面保留补充.md','01_开篇与界面保留补充.md')
        z.write(ROOT/'specs/长期模组路线与引擎边界.md','02_长期模组路线与引擎边界.md')
        z.write(ROOT/'specs/原版更新兼容与自动适配方案.md','03_原版更新兼容与自动适配方案.md')
        z.write(ROOT/'specs/问题处理与兼容验证流程.md','04_问题处理与兼容验证流程.md')
        z.write(ROOT/'briefs/给Suno.md','先读_怎么填写.md')
        z.write(music/'suno_cards.json','曲目参数.json')
        table=io.StringIO(newline='')
        writer=csv.writer(table)
        writer.writerow(['序号','音乐键','时代','用途','标题','纯音乐','人声界面','人声安排','奇异度%','风格影响%','多样性','BPM目标','调式目标','成品秒数'])
        for i,c in enumerate(cards,1):
            writer.writerow([i,c['id'],c['era'],c['purpose'],c['title'],'开' if c['instrumental'] else '关',c['vocalGenderUi'],c['vocalArrangement'],c['weirdness'],c['styleInfluence'],c['diversity'],c['bpmTarget'],c['keyTarget'],c['finalDurationSeconds']])
            add_text(z,f'单曲生成卡/{i:02d}_{c["downloadName"]}.txt',card_text(c))
        z.writestr('曲目总表.csv',table.getvalue().encode('utf-8-sig'))
        add_text(z,'字段说明与依据.md',
          '# 固定参数与生成目标\n\n以用户2026-12-04提供的高级v6截图为操作依据：奇异度、风格影响为百分比，多样性为无／普通／高／超强／最大；本包五档均有使用。\n\n'
          '人声性别控件为男／女；男女合唱或童声通过提示词描述，不假设有额外按钮。截图没有展示的随机种子等控件不编造。固定参数不会消除模型随机性。\n\n'
          '音乐键用于背景配对；标题是播放器曲名。英文风格和歌词栏内容均已逐首写全，中文制作说明不粘进歌词框。\n\n'
          '当前48张覆盖八组前传时代，原版后续时代尚待核对目录，不宣称音乐已经齐备或生成。\n\n'
          '官方功能资料：[v6说明](https://help.suno.com/en/articles/13924481)、[Creative Sliders](https://help.suno.com/en/articles/6141377)。具体界面以用户截图为准。\n')
    outputs.append((path,zip_check(path)))

    path=OUT/'Codex_工程接手包.zip'
    source_index=[]
    used=set()
    def add_source(z,src,target):
        if target in used:return
        data=src.read_bytes()
        z.writestr(target,data)
        used.add(target)
        source_index.append({'source':str(src),'archivePath':target,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()})
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        z.write(ROOT/'specs/项目名称与品牌约定.md','00_项目名称与品牌约定.md')
        z.write(ROOT/'specs/开篇与界面保留补充.md','01_开篇与界面保留补充.md')
        z.write(ROOT/'specs/长期模组路线与引擎边界.md','02_长期模组路线与引擎边界.md')
        z.write(ROOT/'specs/原版更新兼容与自动适配方案.md','03_原版更新兼容与自动适配方案.md')
        z.write(ROOT/'specs/问题处理与兼容验证流程.md','04_问题处理与兼容验证流程.md')
        z.write(ROOT/'briefs/给Codex.md','先读_接手说明.md')
        for p in sorted(ROOT.rglob('*')):
            if p.is_file() and '__pycache__' not in p.parts and p.suffix!='.pyc':
                z.write(p,'project/'+str(p.relative_to(ROOT)))
        allowed={'.c','.h','.S','.inc','.def','.py','.json','.ld','.txt','.md','.xml','.java','.sh'}
        if not NATIVE.is_dir():raise RuntimeError('Native source snapshot missing')
        for p in sorted(NATIVE.rglob('*')):
            if p.is_file() and p.suffix in allowed and not {'__pycache__','toolchain'}.intersection(p.parts):
                add_source(z,p,'reference-source/native-project/'+str(p.relative_to(NATIVE)))
        if not JAVA.is_dir():raise RuntimeError('Final installer overlay missing')
        for p in sorted(JAVA.rglob('*')):
            if p.is_file() and p.suffix in allowed:
                add_source(z,p,'reference-source/installer-overlay/'+str(p.relative_to(JAVA)))
        # Legacy implementations, not proof of a visible entry in the final game.
        search_sources=[
            'game_src/cn/lucian/ttzl/patch/GeneralSearchUi.java',
            'game_src/cn/lucian/ttzl/patch/GeneralSearchBridge.java',
            'game_src/cn/lucian/ttzl/patch/GameControls50.java',
            'game_src/cn/lucian/ttzl/patch/SpeedGear.java',
            'common_src/cn/lucian/ttzl/shared/GeneralSearchIndex.java',
        ]
        for rel in search_sources:
            p=LEGACY_GAME/rel
            if not p.is_file():raise RuntimeError('Search reference source missing: '+rel)
            add_source(z,p,'reference-source/legacy-search/'+rel)
        # Recommendation rotation is approved; private save editors are not.
        planner=LEGACY_RECOMMENDATIONS/'planner20_core.js'
        if not planner.is_file():raise RuntimeError('Legacy recommendation source missing')
        add_source(z,planner,'reference-source/legacy-recommendations/planner20_core.js')
        for rel in ['tests/rotation47.cjs','tests/rotation47.py']:
            p=LEGACY_RECOMMENDATIONS/rel
            if p.is_file():add_source(z,p,'reference-source/legacy-recommendations/'+rel)
        historical=[
          Path('/workspace/Crownless/r48/README.md'),
          Path('/workspace/Crownless/r63/README.md'),
          Path('/workspace/Crownless/r71/README.md'),
          Path('/workspace/Crownless/r80/README.md'),
          Path('/workspace/Crownless-Drive-20261202/handoff.md'),
          Path('/workspace/Crownless-Drive-20261202/integration/portrait_runtime/README.md'),
        ]
        for i,p in enumerate(historical):
            target=f'reference-source/historical-notes/{i+1:02d}_{p.parent.name}_{p.name}'
            if not p.is_file():p=ROOT.parent/target
            if p.is_file():add_source(z,p,target)
        auxiliary=[
          Path('/workspace/Crownless-Followup-20261204/changes/android-ui/candidate/payload/assets/layout.xml'),
          Path('/workspace/Crownless-Followup-20261204/reference-review/integration-audit/payload-catalog.json'),
          NATIVE.parent/'product/native_build92.json',
        ]
        for p in auxiliary:
            target='reference-source/audit/'+p.name
            if not p.is_file():p=ROOT.parent/target
            if p.is_file():add_source(z,p,target)
        add_text(z,'source-index.json',dumped(source_index))
        add_text(z,'reference-source/README.md',
          '# 迁移参考源码\n\n这里保存旧实现的实际源码及最终安装器覆盖层，来源和SHA见根目录source-index.json。它们尚未移植进新项目。\n\n'
          'native-project包含旧模块的共享上下文，不能直接编译并继承其所有玩法。历史说明中的旧决定不覆盖本轮用户决定。原版APK、原生二进制、编译器和历史签发发行包没有重复打入；依赖来源与尚未完成项见接手说明。\n')
        add_text(z,'参考视频与素材链接.txt',links)
    outputs.append((path,zip_check(path)))
    # Read-back verification is opt-in; routine packaging does not run it.
    if VERIFY_PACKAGES:
        with zipfile.ZipFile(path) as z:
            for row in source_index:
                assert hashlib.sha256(z.read(row['archivePath'])).hexdigest()==row['sha256']
    report={'packages':[{'path':str(p),'bytes':p.stat().st_size,'files':count,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p,count in outputs],
            'sunoCards':len(cards),'diversityUsed':sorted({c['diversity'] for c in cards}),
            'vocalArrangements':sorted({c['vocalArrangement'] for c in cards}),
            'sourceSnapshotFiles':len(source_index),'newGameBuilt':False,'audioGenerated':False}
    (ROOT/'evidence/role-packages.json').write_text(dumped(report))
    print(dumped(report))

if __name__=='__main__':main()
