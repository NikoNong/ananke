#!/usr/bin/env python3
"""ANANKE 只读 EW6GRD1 资产解封工具（基于 Purgatory 原版 libew6guard.so 公钥与对称密钥验签解封）。"""
import argparse
import hashlib
import json
import os
import struct
from pathlib import Path
from zipfile import ZipFile
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305

ROOT = Path(__file__).resolve().parents[1]

DEFAULT_TARGETS = (
    'assets/layout.xml',
    'assets/config/def_motion.xml',
    'assets/json/CampaignSettings.json',
    'assets/json/CampaignMajorChapters.json',
    'assets/json/CampaignChapterPresentation.json',
    'assets/json/ConquerSettings.json',
    'assets/json/ArmySettings.json',
    'assets/json/GeneralSettings.json',
    'assets/json/SkillSettings.json',
)


def elf_va(data: bytes, address: int, size: int) -> bytes:
    phoff = struct.unpack_from('<Q', data, 32)[0]
    entsize, count = struct.unpack_from('<HH', data, 54)
    for i in range(count):
        t, _flags, off, va, _pa, fs, _ms, _align = struct.unpack_from('<IIQQQQQQ', data, phoff + i * entsize)
        if t == 1 and va <= address and address + size <= va + fs:
            return data[off + address - va : off + address - va + size]
    raise ValueError(f'VA 0x{address:x} 未落入文件映射段')


def hchacha(key: bytes, nonce: bytes) -> bytes:
    s = list(struct.unpack('<16I', b'expand 32-byte k' + key + nonce))

    def rotate(x: int, n: int) -> int:
        return ((x << n) | (x >> (32 - n))) & 0xFFFFFFFF

    def qr(a: int, b: int, c: int, d: int) -> None:
        s[a] = (s[a] + s[b]) & 0xFFFFFFFF
        s[d] = rotate(s[d] ^ s[a], 16)
        s[c] = (s[c] + s[d]) & 0xFFFFFFFF
        s[b] = rotate(s[b] ^ s[c], 12)
        s[a] = (s[a] + s[b]) & 0xFFFFFFFF
        s[d] = rotate(s[d] ^ s[a], 8)
        s[c] = (s[c] + s[d]) & 0xFFFFFFFF
        s[b] = rotate(s[b] ^ s[c], 7)

    for _ in range(10):
        qr(0, 4, 8, 12); qr(1, 5, 9, 13); qr(2, 6, 10, 14); qr(3, 7, 11, 15)
        qr(0, 5, 10, 15); qr(1, 6, 11, 12); qr(2, 7, 8, 13); qr(3, 4, 9, 14)
    return struct.pack('<8I', *(s[:4] + s[12:]))


def decrypt_ew6grd1(packet: bytes, rel_asset_path: str, key: bytes, public_key: Ed25519PublicKey) -> bytes:
    if not packet.startswith(b'EW6GRD1\0'):
        return packet
    version, header, flags = struct.unpack_from('<HHI', packet, 8)
    plain_len, cipher_len = struct.unpack_from('<QQ', packet, 16)
    if (version, header, flags) != (1, 128, 0) or len(packet) != 128 + cipher_len + 64:
        raise ValueError(f'EW6GRD1 封装头格式异常: {rel_asset_path}')
    expected_path_digest = hashlib.blake2b(rel_asset_path.encode('utf-8'), digest_size=32).digest()
    if packet[80:112] != expected_path_digest:
        raise ValueError(f'EW6GRD1 路径绑定摘要不匹配: {rel_asset_path}')
    public_key.verify(packet[-64:], packet[:-64])
    nonce = packet[56:80]
    plain = ChaCha20Poly1305(hchacha(key, nonce[:16])).decrypt(
        b'\0' * 4 + nonce[16:],
        packet[128:-64] + packet[112:128],
        packet[:112],
    )
    if len(plain) != plain_len:
        raise ValueError(f'EW6GRD1 解封明文长度不匹配: {rel_asset_path}')
    return plain


def unseal_stock_apk(apk_path: Path, out_dir: Path, targets: tuple[str, ...]) -> dict:
    out_dir.mkdir(parents=True, exist_ok=True)
    report = {'apk': str(apk_path), 'results': []}
    with ZipFile(apk_path) as zf:
        guard = zf.read('lib/arm64-v8a/libew6guard.so')
        key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))
        names = set(zf.namelist())

        for asset in targets:
            if asset not in names:
                report['results'].append({'path': asset, 'status': 'missing'})
                continue
            packet = zf.read(asset)
            rel_inside_assets = asset[len('assets/'):] if asset.startswith('assets/') else asset
            try:
                plain = decrypt_ew6grd1(packet, rel_inside_assets, key, pub)
                dest = out_dir / asset
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_bytes(plain)
                report['results'].append({
                    'path': asset,
                    'status': 'unsealed',
                    'sealedBytes': len(packet),
                    'plainBytes': len(plain),
                    'plainSHA256': hashlib.sha256(plain).hexdigest(),
                    'isJson': asset.endswith('.json') and plain.lstrip()[:1] in (b'[', b'{'),
                    'isXml': asset.endswith('.xml') and b'<' in plain[:64],
                })
            except Exception as exc:
                report['results'].append({'path': asset, 'status': 'failed', 'error': f'{type(exc).__name__}: {exc}'})
    return report


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--stock', type=Path, default=Path(os.environ.get('ANANKE_STOCK_APK', 'vendor/stock/ttzl12.5_sign.apk.1')))
    ap.add_argument('--out', type=Path, default=ROOT / 'baselines' / 'purgatory-12.5' / 'unsealed')
    ap.add_argument('--report', type=Path, default=ROOT / 'baselines' / 'purgatory-12.5' / 'unseal-report.json')
    args = ap.parse_args()
    res = unseal_stock_apk(args.stock, args.out, DEFAULT_TARGETS)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(res, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(res, ensure_ascii=False, indent=2))
