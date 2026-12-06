#!/usr/bin/env python3
"""Render the current decisions without treating source presence as playability."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    review = json.loads((ROOT / 'migration/feature_review.json').read_text())
    decisions = json.loads((ROOT / 'migration/retention_decisions.json').read_text())
    answered = {row['id']: row for row in decisions['decisions']}
    lines = [
        '# 历史功能与优化迁移清单', '',
        ('本轮清单的保留决定已全部确认。' if review.get('reviewedCatalogAllAnswered') else '审查进行中。')
        + '决定以 `migration/retention_decisions.json` 为准。源码存在、界面有按钮和实际运行通过分别记录，不能相互代替。', '',
        '原版装备升级沿用原版规则；查将入口已确认在正式 2.9.37 布局中缺失，保留决定不变，需补齐入口。', '',
        '| 编号 | 项目 | 决定 | 核对状态 |', '|---|---|---|---|',
    ]
    for row in review['items']:
        current = {**row, **answered.get(row['id'], {})}
        status = '源码已定位，实际运行待验证' if current.get('sourceEvidence') else '历史记录，源码位置待补查'
        if current['id'] == 'F002':
            status = '正式版布局缺入口，筛选源码仍在'
        if current['id'] == 'F009':
            status = '原版已有；旧版扩展覆盖新增装备'
        if current.get('questionStatus') == 'asked-awaiting-answer':
            status += '；已提问'
        decision = {'keep': '保留', 'remove': '不保留', 'pending': '待决定'}[current['decision']]
        lines.append(f"| {current['id']} | {current['title']} | {decision} | {status} |")
    lines += ['', '最初保留的六项、两类读档、安装器稳定性和新主菜单配乐要求继续有效。未回答不算同意；旧源码归档不等于迁移启用。', '']
    (ROOT / 'specs/历史功能与优化迁移清单.md').write_text('\n'.join(lines))


if __name__ == '__main__':
    main()
