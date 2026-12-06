#!/usr/bin/env python3
"""ANANKE Suno 分享链接音频接入管线端到端自动化回归测试。"""
import http.server
import json
import shutil
import socketserver
import subprocess
import tempfile
import threading
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXTRACT_SCRIPT = ROOT / 'tools_v1.2' / 'extract_suno_share.py'
CARDS_JSON = ROOT / 'project' / 'music' / 'suno_cards.json'
MENU_POOL_JSON = ROOT / 'build' / 'generated' / 'data' / 'ananke_menu_era_pool.json'


def make_sample_m4a(out_path: Path) -> bytes:
    subprocess.check_call([
        'ffmpeg', '-y', '-loglevel', 'error',
        '-f', 'lavfi', '-i', 'sine=frequency=440:duration=0.6',
        '-c:a', 'aac', '-b:a', '96k',
        str(out_path),
    ])
    data = out_path.read_bytes()
    assert len(data) > 4096
    return data


def run_test():
    # 1. 先运行 --verify-cards 预检全部 54 首和 14 套时代主菜单配对
    out_verify = subprocess.check_output([
        'python3', str(EXTRACT_SCRIPT),
        '--verify-cards',
        '--cards', str(CARDS_JSON),
        '--menu-pool', str(MENU_POOL_JSON),
    ], text=True)
    verify_res = json.loads(out_verify)
    assert verify_res['status'] == 'PASS', verify_res
    assert verify_res['totalCards'] == 54

    with tempfile.TemporaryDirectory(prefix='ananke-suno-test-') as tmp:
        tmp_dir = Path(tmp)
        sample_m4a = make_sample_m4a(tmp_dir / 'sample.m4a')

        clip1 = '11111111-2222-3333-4444-555555555551'
        clip2 = '11111111-2222-3333-4444-555555555552'
        clip3 = '11111111-2222-3333-4444-555555555553'
        playlist_id = 'aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee'

        class MockSunoHandler(http.server.BaseHTTPRequestHandler):
            def log_message(self, format, *args):
                pass

            def do_GET(self):
                if self.path.startswith(f'/api/playlist/{playlist_id}/?page=1'):
                    payload = {
                        'playlist_clips': [
                            {'clip': {'id': clip1, 'title': 'ANANKE - Bay of Ilium', 'audio_url': f'http://127.0.0.1:{port}/cdn/{clip1}.m4a'}},
                            {'clip': {'id': clip2, 'title': 'ANANKE - Bay of Ilium', 'audio_url': f'http://127.0.0.1:{port}/cdn/{clip2}.m4a'}},
                            {'clip': {'id': clip3, 'title': 'ANANKE - Roads of the Empire', 'audio_url': f'http://127.0.0.1:{port}/cdn/{clip3}.m4a'}},
                        ]
                    }
                    body = json.dumps(payload).encode('utf-8')
                    self.send_response(200)
                    self.send_header('Content-Type', 'application/json')
                    self.send_header('Content-Length', str(len(body)))
                    self.end_headers()
                    self.wfile.write(body)
                elif self.path.startswith(f'/api/playlist/{playlist_id}/?page=2'):
                    body = json.dumps({'playlist_clips': []}).encode('utf-8')
                    self.send_response(200)
                    self.send_header('Content-Type', 'application/json')
                    self.send_header('Content-Length', str(len(body)))
                    self.end_headers()
                    self.wfile.write(body)
                elif self.path.startswith('/cdn/') and self.path.endswith('.m4a'):
                    self.send_response(200)
                    self.send_header('Content-Type', 'audio/mp4')
                    self.send_header('Content-Length', str(len(sample_m4a)))
                    self.end_headers()
                    self.wfile.write(sample_m4a)
                else:
                    self.send_response(404)
                    self.end_headers()

        with socketserver.TCPServer(('127.0.0.1', 0), MockSunoHandler) as httpd:
            port = httpd.server_address[1]
            t = threading.Thread(target=httpd.serve_forever, daemon=True)
            t.start()
            try:
                # 2. 测试 --keep-m4a 原始母带直拉分支
                out_m4a_dir = tmp_dir / 'out_m4a'
                subprocess.check_call([
                    'python3', str(EXTRACT_SCRIPT),
                    f'https://suno.com/playlist/{playlist_id}',
                    '--cards', str(CARDS_JSON),
                    '--api-base', f'http://127.0.0.1:{port}',
                    '--keep-m4a',
                    '--delay', '0',
                    '--out', str(out_m4a_dir),
                ])
                assert (out_m4a_dir / 'menu_epic_A.m4a').is_file()
                assert (out_m4a_dir / 'menu_epic_B.m4a').is_file()
                assert (out_m4a_dir / 'menu_empire_A.m4a').is_file()

                # 3. 测试 ffmpeg 320kbps MP3 转码 + 响度统一 (--normalize-lufs -16) 分支
                out_mp3_dir = tmp_dir / 'out_mp3'
                subprocess.check_call([
                    'python3', str(EXTRACT_SCRIPT),
                    f'https://suno.com/playlist/{playlist_id}',
                    '--cards', str(CARDS_JSON),
                    '--api-base', f'http://127.0.0.1:{port}',
                    '--normalize-lufs', '-16',
                    '--delay', '0',
                    '--out', str(out_mp3_dir),
                ])
                manifest = json.loads((out_mp3_dir / 'suno_extraction_manifest.json').read_text(encoding='utf-8'))
                assert len(manifest) == 3
                assert [m['savedFile'] for m in manifest] == ['menu_epic_A.mp3', 'menu_epic_B.mp3', 'menu_empire_A.mp3']
                assert all(m['matchedCard'] is True for m in manifest)
                for m in manifest:
                    assert (out_mp3_dir / m['savedFile']).stat().st_size > 4096
            finally:
                httpd.shutdown()

    report_out = ROOT / 'reports' / 'suno_pipeline_test_report.json'
    report_out.parent.mkdir(parents=True, exist_ok=True)
    report_out.write_text(json.dumps({
        'schema': 1,
        'status': 'PASS',
        'cardsVerification': verify_res,
        'testedModes': ['--verify-cards', '--keep-m4a', 'ffmpeg-320k-mp3-loudnorm'],
        'mappedSamples': ['menu_epic_A', 'menu_epic_B', 'menu_empire_A'],
    }, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('ALL SUNO PIPELINE END-TO-END TESTS PASSED')


if __name__ == '__main__':
    run_test()
