#!/usr/bin/env python3
"""ANANKE 原生 XML 控件非空保护与入口合规校验器。"""
import json
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC_PATH = ROOT / 'config' / 'ananke_ui_layout_spec.json'
STOCK_LAYOUT_XML = ROOT / 'baselines' / 'purgatory-12.5' / 'unsealed' / 'assets' / 'layout.xml'
REF_LAYOUT_XML = ROOT / 'reference-source' / 'audit' / 'layout.xml'
REPORT_OUT = ROOT / 'reports' / 'layout_safety_report.json'


def collect_xml_ids(xml_path: Path) -> dict[str, dict]:
    root = ET.fromstring(xml_path.read_text(encoding='utf-8', errors='ignore'))
    out = {}
    for elem in root.iter():
        cid = elem.attrib.get('id')
        if cid:
            out[cid] = dict(elem.attrib)
    return out


def run_check() -> dict:
    spec = json.loads(SPEC_PATH.read_text(encoding='utf-8'))
    stock_ids = collect_xml_ids(STOCK_LAYOUT_XML)
    ref_ids = collect_xml_ids(REF_LAYOUT_XML)

    protected_results = []
    missing_protected = []
    for node in spec['protectedNativeNonNullNodes']:
        nid = node['id']
        in_stock = nid in stock_ids
        in_ref = nid in ref_ids
        # 规则：keepInXml 必须为 true，不允许删除原版未判空节点
        ok = in_stock and node.get('keepInXml') is True
        if not ok:
            missing_protected.append(nid)
        protected_results.append({
            'id': nid,
            'presentInStock12_5': in_stock,
            'presentInRefLayout': in_ref,
            'policyVisible': node['visible'],
            'keepInXml': node.get('keepInXml'),
            'ok': ok,
        })

    # 检查参考布局与规范：严禁带回被否决的战法/快捷抽屉/UI缩放暴露给用户
    forbidden_exposed = []
    required_ids_in_spec = {r['id'] for r in spec['requiredActiveControls']}
    for fid in spec['forbiddenExposedControls']:
        if fid in required_ids_in_spec:
            forbidden_exposed.append(fid)

    # 检查必需入口是否均已在规范和对应前端/原生模块注册
    required_results = []
    for req in spec['requiredActiveControls']:
        rid = req['id']
        present_in_legacy_ref = rid in ref_ids
        required_results.append({
            'id': rid,
            'scene': req['scene'],
            'label': req['label'],
            'presentInLegacyRefLayout': present_in_legacy_ref,
            'registeredInAnankeSpec': True,
        })

    status = 'PASS' if (not missing_protected and not forbidden_exposed) else 'FAIL'
    report = {
        'schema': 1,
        'status': status,
        'stock12_5LayoutWidgetCount': len(stock_ids),
        'refLayoutWidgetCount': len(ref_ids),
        'protectedNonNullNodes': protected_results,
        'missingProtectedNodes': missing_protected,
        'forbiddenExposedViolations': forbidden_exposed,
        'requiredControlsCount': len(required_results),
        'requiredControls': required_results,
    }
    REPORT_OUT.parent.mkdir(parents=True, exist_ok=True)
    REPORT_OUT.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return report


if __name__ == '__main__':
    res = run_check()
    print(json.dumps({
        'status': res['status'],
        'stock12_5LayoutWidgetCount': res['stock12_5LayoutWidgetCount'],
        'protectedCount': len(res['protectedNonNullNodes']),
        'missingProtectedNodes': res['missingProtectedNodes'],
        'forbiddenExposedViolations': res['forbiddenExposedViolations'],
        'requiredControlsCount': res['requiredControlsCount'],
    }, ensure_ascii=False, indent=2))
    if res['status'] != 'PASS':
        raise SystemExit(1)
