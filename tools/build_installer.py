#!/usr/bin/env python3
"""ANANKE Installer (cn.lucian.ananke.installer) 自动化构建、载荷打包、16KB 对齐、签发与验签脚本。"""
import argparse
import hashlib
import json
import os
import shutil
import struct
import subprocess
import zipfile
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
INSTALLER_DIR = ROOT / 'installer'
BUILD_DIR = ROOT / 'build' / 'installer'
PAYLOAD_DIR = ROOT / 'build' / 'installer_payload'
DIST_DIR = ROOT / 'build' / 'dist'
KEYSTORE_PATH = ROOT / 'build' / 'keystore' / 'ananke-dev.jks'
REPORT_OUT = ROOT / 'reports' / 'installer_build_verification.json'

BASELINES_JSON = ROOT / 'tools_v1.2' / 'baselines.json'
STOCK_ENGINE = ROOT / 'baselines' / 'purgatory-12.5' / 'original' / 'lib' / 'arm64-v8a' / 'libeuropean-war-6w.so'
BUILT_ENGINE = ROOT / 'build' / 'native_ananke_125' / 'libeuropean-war-6w.so'
SEALED_DIR = ROOT / 'build' / 'sealed_assets_125'
PATCHED_META = ROOT / 'build' / 'patched_meta_125'
FONTS_DIR = ROOT / 'build' / 'fonts_125'
GROK_RUNTIME_DIR = ROOT / 'build' / 'grok_runtime_assets'
GAME_BRIDGE_DEX = ROOT / 'build' / 'game_bridge' / 'classes7.dex'
PLACEHOLDERS_DIR = ROOT / 'build' / 'placeholders'
RETAINED_DIR = ROOT / 'build' / 'assets_retained'
GUARD_TEMPLATE = ROOT / 'build' / 'toolchain' / 'guard' / 'original-guard-template.bin'
CERT_ENVELOPE = ROOT / 'build' / 'toolchain' / 'guard' / 'certificate-envelope.bin'
BCPROV_JAR = ROOT / 'build' / 'toolchain' / 'libs' / 'bcprov-jdk18on-1.80.jar'

ANDROID_SDK = Path(os.environ.get('ANDROID_HOME', '/opt/android-sdk'))
BUILD_TOOLS = ANDROID_SDK / 'build-tools' / '35.0.0'
ANDROID_JAR = ANDROID_SDK / 'platforms' / 'android-34' / 'android.jar'
APKSIGNER_JAR = BUILD_TOOLS / 'lib' / 'apksigner.jar'


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def ensure_launcher_icon() -> None:
    icon_path = INSTALLER_DIR / 'res' / 'mipmap-xxxhdpi' / 'ic_launcher.png'
    icon_path.parent.mkdir(parents=True, exist_ok=True)
    if icon_path.exists():
        return
    img = Image.new('RGBA', (192, 192), (34, 24, 18, 255))
    d = ImageDraw.Draw(img)
    d.ellipse([12, 12, 180, 180], fill=(58, 36, 24, 255), outline=(228, 188, 96, 255), width=8)
    d.polygon([(96, 36), (144, 148), (118, 148), (96, 94), (74, 148), (48, 148)], fill=(236, 198, 112, 255))
    img.save(icon_path, 'PNG')


def require_ks_pass_env() -> None:
    if not os.environ.get('ANANKE_KS_PASS'):
        raise SystemExit('ERROR: Environment variable ANANKE_KS_PASS is required for keystore signing.')


def ensure_dev_keystore() -> None:
    require_ks_pass_env()
    KEYSTORE_PATH.parent.mkdir(parents=True, exist_ok=True)
    if KEYSTORE_PATH.exists():
        return
    subprocess.check_call([
        'keytool', '-genkeypair', '-v',
        '-keystore', str(KEYSTORE_PATH),
        '-alias', 'ananke_dev',
        '-keyalg', 'RSA',
        '-keysize', '2048',
        '-validity', '10000',
        '-storepass:env', 'ANANKE_KS_PASS',
        '-keypass:env', 'ANANKE_KS_PASS',
        '-dname', 'CN=ANANKE Dev, OU=Engineering, O=ANANKE, L=Unknown, ST=Unknown, C=XX',
    ], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def build_xor_delta(stock_bytes: bytes, built_bytes: bytes) -> bytes:
    """Build XOR patch chunks <u32 offset, u32 size, xor_data> with immediate round-trip check."""
    if len(built_bytes) < len(stock_bytes):
        raise ValueError('Built engine shorter than stock engine')
    stock_padded = stock_bytes + b'\x00' * (len(built_bytes) - len(stock_bytes))
    block = 4096
    n = len(built_bytes)
    dirty_runs: list[list[int]] = []
    pos = 0
    while pos < n:
        end = min(pos + block, n)
        if stock_padded[pos:end] != built_bytes[pos:end]:
            if dirty_runs and pos - dirty_runs[-1][1] <= 4096:
                dirty_runs[-1][1] = end
            else:
                dirty_runs.append([pos, end])
        pos = end

    out = bytearray()
    for start, end in dirty_runs:
        length = end - start
        a_int = int.from_bytes(stock_padded[start:end], 'little')
        b_int = int.from_bytes(built_bytes[start:end], 'little')
        xor_chunk = (a_int ^ b_int).to_bytes(length, 'little')
        out += struct.pack('<II', start, length) + xor_chunk

    # Round-trip verify reconstruction
    recon = bytearray(stock_padded)
    cur = 0
    while cur < len(out):
        off, sz = struct.unpack_from('<II', out, cur)
        cur += 8
        a_int = int.from_bytes(recon[off:off + sz], 'little')
        b_int = int.from_bytes(out[cur:cur + sz], 'little')
        recon[off:off + sz] = (a_int ^ b_int).to_bytes(sz, 'little')
        cur += sz
    assert cur == len(out) and bytes(recon) == built_bytes, 'Engine XOR delta round-trip mismatch'
    return bytes(out)


def stage_payload() -> dict:
    for req in (STOCK_ENGINE, BUILT_ENGINE, SEALED_DIR, PATCHED_META, PLACEHOLDERS_DIR, RETAINED_DIR, GUARD_TEMPLATE, CERT_ENVELOPE, FONTS_DIR, GROK_RUNTIME_DIR, GAME_BRIDGE_DEX):
        if not req.exists():
            raise FileNotFoundError(f'Missing required Alpha-1 payload input: {req}')

    baselines = json.loads(BASELINES_JSON.read_text(encoding='utf-8'))
    b125 = baselines['registeredBaselines']['purgatory-12.5']

    if PAYLOAD_DIR.exists():
        shutil.rmtree(PAYLOAD_DIR)
    PAYLOAD_DIR.mkdir(parents=True, exist_ok=True)

    stock_raw = STOCK_ENGINE.read_bytes()
    built_raw = BUILT_ENGINE.read_bytes()
    delta_bytes = build_xor_delta(stock_raw, built_raw)
    delta_path = PAYLOAD_DIR / 'game.delta'
    delta_path.write_bytes(delta_bytes)

    man_path = PATCHED_META / 'AndroidManifest.xml'
    arsc_path = PATCHED_META / 'resources.arsc'
    if not man_path.is_file() or not arsc_path.is_file():
        raise FileNotFoundError('Missing patched AndroidManifest.xml / resources.arsc in build/patched_meta_125')

    overlay_paths: set[str] = set()
    overlay_zip = PAYLOAD_DIR / 'overlay.zip'
    with zipfile.ZipFile(overlay_zip, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        zf.write(man_path, 'AndroidManifest.xml')
        overlay_paths.add('AndroidManifest.xml')
        zf.write(arsc_path, 'resources.arsc')
        overlay_paths.add('resources.arsc')
        zf.write(GAME_BRIDGE_DEX, 'classes7.dex', compress_type=zipfile.ZIP_DEFLATED)
        overlay_paths.add('classes7.dex')
        for p in sorted(SEALED_DIR.rglob('*')):
            if p.is_file():
                rel = str(p.relative_to(SEALED_DIR))
                if rel in overlay_paths:
                    raise ValueError(f'Duplicate overlay path: {rel}')
                overlay_paths.add(rel)
                zf.write(p, rel, compress_type=zipfile.ZIP_STORED)
        for p in sorted(FONTS_DIR.rglob('*')):
            if p.is_file():
                rel = str(p.relative_to(FONTS_DIR))
                if rel in overlay_paths:
                    raise ValueError(f'Duplicate font overlay path: {rel}')
                overlay_paths.add(rel)
                zf.write(p, rel, compress_type=zipfile.ZIP_DEFLATED)
        grok_res_dir = GROK_RUNTIME_DIR / 'res'
        if grok_res_dir.exists():
            for p in sorted(grok_res_dir.rglob('*')):
                if p.is_file():
                    rel = str(p.relative_to(GROK_RUNTIME_DIR))
                    if rel in overlay_paths:
                        raise ValueError(f'Duplicate Grok res overlay path: {rel}')
                    overlay_paths.add(rel)
                    zf.write(p, rel, compress_type=zipfile.ZIP_DEFLATED)

    content_paths: set[str] = set()
    superseded_placeholders = 0
    content_zip = PAYLOAD_DIR / 'content.zip'
    with zipfile.ZipFile(content_zip, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        grok_assets_dir = GROK_RUNTIME_DIR / 'assets'
        if grok_assets_dir.exists():
            for p in sorted(grok_assets_dir.rglob('*')):
                if p.is_file():
                    rel = str(p.relative_to(GROK_RUNTIME_DIR))
                    if rel in overlay_paths or rel in content_paths:
                        raise ValueError(f'Path collision for Grok asset: {rel}')
                    content_paths.add(rel)
                    zf.write(p, rel, compress_type=zipfile.ZIP_DEFLATED)
        for p in sorted(PLACEHOLDERS_DIR.rglob('*')):
            if p.is_file():
                rel = str(p.relative_to(PLACEHOLDERS_DIR))
                if rel in overlay_paths:
                    raise ValueError(f'Path collision across overlay/placeholder: {rel}')
                if rel in content_paths:
                    superseded_placeholders += 1
                    continue
                content_paths.add(rel)
                zf.write(p, rel, compress_type=zipfile.ZIP_DEFLATED)
        for p in sorted(RETAINED_DIR.rglob('*')):
            if p.is_file():
                rel = str(p.relative_to(RETAINED_DIR))
                if rel in overlay_paths or rel in content_paths:
                    raise ValueError(f'Path collision across overlay/content: {rel}')
                content_paths.add(rel)
                zf.write(p, rel, compress_type=zipfile.ZIP_DEFLATED)
    print(f'[stage_payload] overlay={len(overlay_paths)} content={len(content_paths)} supersededPlaceholders={superseded_placeholders}')

    guard_dst = PAYLOAD_DIR / 'original-guard-template.bin'
    env_dst = PAYLOAD_DIR / 'certificate-envelope.bin'
    shutil.copy2(GUARD_TEMPLATE, guard_dst)
    shutil.copy2(CERT_ENVELOPE, env_dst)

    props = {
        'profile': 'ananke-12.5',
        'original': b125['sha256'],
        'originalBytes': str(b125['bytes']),
        'engineBase': sha256_bytes(stock_raw),
        'engineBytes': str(len(built_raw)),
        'engineResult': sha256_bytes(built_raw),
        'overlay': sha256_file(overlay_zip),
        'content': sha256_file(content_zip),
        'delta': sha256_bytes(delta_bytes),
        'guardTemplate': sha256_file(guard_dst),
        'certificateEnvelope': sha256_file(env_dst),
        'manifest': sha256_file(man_path),
        'resources': sha256_file(arsc_path),
    }
    props_text = '\n'.join(f'{k}={v}' for k, v in props.items()) + '\n'
    (PAYLOAD_DIR / 'patch.properties').write_text(props_text, encoding='utf-8')
    return {
        'overlayEntries': len(overlay_paths),
        'contentEntries': len(content_paths),
        'deltaBytes': len(delta_bytes),
        'overlayZipBytes': overlay_zip.stat().st_size,
        'contentZipBytes': content_zip.stat().st_size,
        'props': props,
    }


def strip_jar_for_d8(src_jar: Path, dst_jar: Path) -> Path:
    with zipfile.ZipFile(src_jar, 'r') as zin, zipfile.ZipFile(dst_jar, 'w', compression=zipfile.ZIP_DEFLATED) as zout:
        for item in zin.infolist():
            if item.is_dir():
                continue
            name = item.filename
            if name.startswith('META-INF/') or name == 'module-info.class' or name.endswith('/module-info.class'):
                continue
            zout.writestr(name, zin.read(name))
    return dst_jar


def run_build(out_apk: Path) -> dict:
    out_apk = out_apk.resolve()
    for tool in (BUILD_TOOLS / 'aapt2', BUILD_TOOLS / 'd8', BUILD_TOOLS / 'zipalign', BUILD_TOOLS / 'apksigner', ANDROID_JAR, BCPROV_JAR, APKSIGNER_JAR):
        if not tool.exists():
            raise FileNotFoundError(f'缺少 Android 构建组件: {tool}')

    ensure_launcher_icon()
    ensure_dev_keystore()
    payload_info = stage_payload()

    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    res_zip = BUILD_DIR / 'res.zip'
    gen_dir = BUILD_DIR / 'gen'
    cls_dir = BUILD_DIR / 'classes'
    dex_dir = BUILD_DIR / 'dex'
    for d in (gen_dir, cls_dir, dex_dir, DIST_DIR):
        d.mkdir(parents=True, exist_ok=True)

    # 1. aapt2 compile + link
    subprocess.check_call([
        str(BUILD_TOOLS / 'aapt2'), 'compile',
        '--dir', str(INSTALLER_DIR / 'res'),
        '-o', str(res_zip),
    ])
    unaligned_apk = BUILD_DIR / 'unaligned.apk'
    subprocess.check_call([
        str(BUILD_TOOLS / 'aapt2'), 'link',
        '-o', str(unaligned_apk),
        '-I', str(ANDROID_JAR),
        '--manifest', str(INSTALLER_DIR / 'AndroidManifest.xml'),
        '--java', str(gen_dir),
        '--min-sdk-version', '26',
        '--target-sdk-version', '34',
        '--version-code', '10003',
        '--version-name', '1.0.0-alpha3',
        str(res_zip),
    ])

    # 2. javac 编译安装器与生成的 R.java (带 bcprov 与 apksigner)
    java_files = sorted(
        [str(p) for p in (INSTALLER_DIR / 'src').rglob('*.java')]
        + [str(p) for p in gen_dir.rglob('*.java')]
    )
    javac_cp = os.pathsep.join([str(ANDROID_JAR), str(BCPROV_JAR), str(APKSIGNER_JAR)])
    subprocess.check_call([
        'javac', '--release', '17',
        '-Xlint:unchecked',
        '-classpath', javac_cp,
        '-d', str(cls_dir),
        *java_files,
    ])

    # 3. 清理 JAR 元数据后 d8 生成全部 classes*.dex (multi-dex 适配 bcprov + apksig)
    clean_bcprov = strip_jar_for_d8(BCPROV_JAR, BUILD_DIR / 'clean_bcprov.jar')
    clean_apksig = strip_jar_for_d8(APKSIGNER_JAR, BUILD_DIR / 'clean_apksigner.jar')
    app_classes_jar = BUILD_DIR / 'installer_app.jar'
    with zipfile.ZipFile(app_classes_jar, 'w', compression=zipfile.ZIP_DEFLATED) as zf:
        for p in sorted(cls_dir.rglob('*.class')):
            zf.write(p, str(p.relative_to(cls_dir)))

    subprocess.check_call([
        str(BUILD_TOOLS / 'd8'),
        '--min-api', '26',
        '--lib', str(ANDROID_JAR),
        '--output', str(dex_dir),
        str(app_classes_jar),
        str(clean_bcprov),
        str(clean_apksig),
    ])

    dex_files = sorted(dex_dir.glob('classes*.dex'))
    if not dex_files:
        raise RuntimeError('d8 produced no classes*.dex')

    # 4. 打包全部 DEX 与 assets/payload/*，并 16KB/4B 对齐 + 签发
    with zipfile.ZipFile(unaligned_apk, 'a') as zf:
        for dex in dex_files:
            zf.write(dex, dex.name, compress_type=zipfile.ZIP_DEFLATED)
        for p in sorted(PAYLOAD_DIR.rglob('*')):
            if p.is_file():
                rel = f'assets/payload/{p.relative_to(PAYLOAD_DIR)}'
                ctype = zipfile.ZIP_STORED if p.suffix in ('.zip',) else zipfile.ZIP_DEFLATED
                zf.write(p, rel, compress_type=ctype)

    aligned_apk = BUILD_DIR / 'aligned.apk'
    subprocess.check_call([
        str(BUILD_TOOLS / 'zipalign'), '-P', '16', '-f', '4',
        str(unaligned_apk), str(aligned_apk),
    ])

    subprocess.check_call([
        str(BUILD_TOOLS / 'apksigner'), 'sign',
        '--min-sdk-version', '26',
        '--ks', str(KEYSTORE_PATH),
        '--ks-key-alias', 'ananke_dev',
        '--ks-pass', 'env:ANANKE_KS_PASS',
        '--key-pass', 'env:ANANKE_KS_PASS',
        '--out', str(out_apk),
        str(aligned_apk),
    ])

    # 5. 实测验证签名、对齐与清单元数据
    verify_out = subprocess.check_output([
        str(BUILD_TOOLS / 'apksigner'), 'verify', '--verbose', '--print-certs', str(out_apk)
    ], text=True)
    subprocess.check_call([
        str(BUILD_TOOLS / 'zipalign'), '-c', '-P', '16', '4', str(out_apk)
    ])
    badging = subprocess.check_output([
        str(BUILD_TOOLS / 'aapt2'), 'dump', 'badging', str(out_apk)
    ], text=True)

    assert "package: name='cn.lucian.ananke.installer'" in badging
    assert "application-label:'ANANKE Installer'" in badging
    assert "versionCode='10004'" in badging
    assert "versionName='1.0.0-alpha3'" in badging

    apk_sha = sha256_file(out_apk)
    outer_zip = out_apk.with_suffix('.apk.zip')
    with zipfile.ZipFile(outer_zip, 'w', compression=zipfile.ZIP_STORED) as zf:
        zf.write(out_apk, out_apk.name, compress_type=zipfile.ZIP_STORED)
    outer_zip_sha = sha256_file(outer_zip)
    report = {
        'schema': 1,
        'status': 'PASS',
        'apkPath': str(out_apk.relative_to(ROOT)),
        'apkBytes': out_apk.stat().st_size,
        'apkSHA256': apk_sha,
        'outerZipPath': str(outer_zip.relative_to(ROOT)),
        'outerZipBytes': outer_zip.stat().st_size,
        'outerZipSHA256': outer_zip_sha,
        'applicationId': 'cn.lucian.ananke.installer',
        'applicationLabel': 'ANANKE Installer',
        'versionName': '1.0.0-alpha3',
        'versionCode': '10004',
        'dexCount': len(dex_files),
        'dexFiles': [d.name for d in dex_files],
        'payload': payload_info,
        'zipalignP16Verified': True,
        'apksignerVerified': 'Verifies' in verify_out or 'Verified using' in verify_out,
        'badgingHead': badging.splitlines()[:6],
    }
    REPORT_OUT.parent.mkdir(parents=True, exist_ok=True)
    REPORT_OUT.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return report


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out', type=Path, default=DIST_DIR / 'ANANKE-Installer-1.0.0-alpha3.apk')
    args = ap.parse_args()
    res = run_build(args.out)
    print(json.dumps(res, ensure_ascii=False, indent=2))
