#!/usr/bin/env python3
"""AG05 N11.2 Step 4 & Step 5: 主菜单视频路线 A 离线混合公式逐像素差（MAD）模拟与 14 套首帧 img_title 占位离线合成。

严格遵循 N0.3 / N0.12 / N11.2：
- 不硬编码任何临时路径，全部通过命令行参数传入；
- Step 4：按 OpenGL ES 实际混合公式（glClearColor(0,0,0,0) + glBlendFunc(SRC_ALPHA, ONE_MINUS_SRC_ALPHA)）
  模拟单层及双层半透明 UI 写入 RGBA 帧缓冲，再按 Android SurfaceFlinger 预乘 alpha 合成公式叠到视频帧上，
  与正确混合（glBlendFuncSeparate 分离 alpha 通道：srcA=ONE, dstA=ONE_MINUS_SRC_ALPHA）预期图做逐像素差，
  输出平均绝对差（MAD）报告与并排对比合成图；
- Step 5：在 16:9 逻辑画布（1332×750，scale=1.0）下将实际 763×351 img_title（margin=(40,18)，可见区 (46,24)–(666,261)，
  即屏幕像素 (86,42)–(706,279)，占 6.5%–53.0% 宽 × 5.6%–37.2% 高）叠到 14 套首帧图上，输出 14 张单图 + 总览网格图 + 重叠度量表。
"""
from __future__ import annotations

import argparse
import glob
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]

LOGICAL_W = 1332
LOGICAL_H = 750
TITLE_W = 763
TITLE_H = 351
TITLE_X = 40
TITLE_Y = 18
VIS_BOX = (46, 24, 666, 261)  # Stock 763x351 visible alpha box


def build_ananke_title_763x351(logo_627_path: Path) -> Image.Image:
    """将 627×190 ANANKE_logo.png 按原版可见框中心对齐放入 763×351 透明画布（保持 scale=1.0）。"""
    canvas = Image.new("RGBA", (TITLE_W, TITLE_H), (0, 0, 0, 0))
    logo = Image.open(logo_627_path).convert("RGBA")
    # 原版可见框中心 ((46+666)/2, (24+261)/2) = (356, 142.5)
    cx, cy = (VIS_BOX[0] + VIS_BOX[2]) // 2, (VIS_BOX[1] + VIS_BOX[3]) // 2
    px = max(0, cx - logo.width // 2)
    py = max(0, cy - logo.height // 2)
    canvas.alpha_composite(logo, (px, py))
    return canvas


def build_synthetic_main_menu_ui_layers(title_img: Image.Image) -> list[np.ndarray]:
    """构造 1332×750 主菜单半透明 UI 图层序列（用于 Step 4 真实模拟单层与多层 GL 绘制）。

    Layer 1:
      - 右侧 gbox_modes 6 个半透明暗金按钮底板（370×70, gap=10, margin=(0,0,0,34)，分别涵盖 alpha=0.35, 0.50, 0.65, 0.80 及标准 0.55）
      - 左下 btn_save_local (190×62, margin=(34,0,0,118), alpha=0.55) 与 bottom_box 圆形底板 (alpha=0.50)
      - 左上 img_title 底部柔和暗影背衬（模拟半透明羽化阴影 alpha 0..0.45）
    Layer 2:
      - img_title 本体（763×351，含大量抗锯齿与发光半透明边缘像素）
      - 按钮金色描边与高光条（模拟第 2 次半透明叠加绘制，暴露双层 alpha 衰减）
    """
    l1 = Image.new("RGBA", (LOGICAL_W, LOGICAL_H), (0, 0, 0, 0))
    d1 = ImageDraw.Draw(l1)

    # Soft shadow behind title
    for r in range(28, 0, -2):
        a = int(4.0 * (29 - r))  # up to ~112/255 (~0.44)
        d1.rounded_rectangle(
            [TITLE_X + 40 - r, TITLE_Y + 24 - r, TITLE_X + 670 + r, TITLE_Y + 255 + r],
            radius=28,
            fill=(12, 10, 8, min(115, a // 3)),
        )

    # 6 mode buttons in gbox_modes (x: 1332-370=962 .. 1332, bottom margin 34, height 470: 6*70 + 5*10 = 470 -> y_top = 750-34-470 = 246)
    btn_alphas = [0.35, 0.50, 0.55, 0.65, 0.75, 0.50]
    y0 = LOGICAL_H - 34 - 470
    for i, a_float in enumerate(btn_alphas):
        by = y0 + i * 80
        d1.rounded_rectangle(
            [LOGICAL_W - 370, by, LOGICAL_W - 16, by + 70],
            radius=10,
            fill=(28, 22, 16, int(round(a_float * 255))),
        )

    # Bottom-left btn_save_local (34, 750-118-62=570, w=190, h=62) & bottom_box
    d1.rounded_rectangle([34, 570, 34 + 190, 570 + 62], radius=8, fill=(28, 22, 16, int(0.55 * 255)))
    for bx in (34, 34 + 74 + 30, 34 + (74 + 30) * 2):
        d1.ellipse([bx, 750 - 34 - 74, bx + 74, 750 - 34], fill=(28, 22, 16, int(0.50 * 255)))

    l2 = Image.new("RGBA", (LOGICAL_W, LOGICAL_H), (0, 0, 0, 0))
    l2.paste(title_img, (TITLE_X, TITLE_Y))
    d2 = ImageDraw.Draw(l2)
    for i in range(6):
        by = y0 + i * 80
        # Semi-transparent warm-gold inner highlight + border drawn as 2nd GL draw call over button base
        d2.rounded_rectangle(
            [LOGICAL_W - 368, by + 2, LOGICAL_W - 18, by + 68],
            radius=9,
            outline=(228, 199, 141, int(0.60 * 255)),
            width=2,
        )
        d2.rectangle(
            [LOGICAL_W - 350, by + 24, LOGICAL_W - 120, by + 46],
            fill=(235, 214, 170, int(0.45 * 255)),
        )

    arr1 = np.asarray(l1, dtype=np.float32) / 255.0
    arr2 = np.asarray(l2, dtype=np.float32) / 255.0
    return [arr1, arr2]


def sim_gl_and_surfaceflinger(video_rgb: np.ndarray, layers: list[np.ndarray], separate_alpha: bool) -> tuple[np.ndarray, np.ndarray]:
    """模拟 GL 清屏 (0,0,0,0) 后依次绘制半透明图层，再由 Android SurfaceFlinger 按预乘 alpha 合成到 video_rgb。"""
    fb = np.zeros((video_rgb.shape[0], video_rgb.shape[1], 4), dtype=np.float32)  # glClearColor(0,0,0,0)
    for src in layers:
        src_rgb = src[..., :3]
        src_a = src[..., 3:4]
        dst_rgb = fb[..., :3]
        dst_a = fb[..., 3:4]

        # RGB blend: GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA
        out_rgb = src_rgb * src_a + dst_rgb * (1.0 - src_a)
        if separate_alpha:
            # glBlendFuncSeparate(..., srcAlpha=GL_ONE, dstAlpha=GL_ONE_MINUS_SRC_ALPHA)
            out_a = src_a * 1.0 + dst_a * (1.0 - src_a)
        else:
            # Unseparated glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA): srcAlpha=GL_SRC_ALPHA!
            out_a = src_a * src_a + dst_a * (1.0 - src_a)
        fb = np.concatenate([out_rgb, out_a], axis=-1)

    # Android Window Composer / HWC treats PixelFormat.TRANSLUCENT Surface as premultiplied RGBA:
    # Out_RGB = clamp(FB_RGB + Video_RGB * (1 - FB_A), 0, 1)
    comp_rgb = np.clip(fb[..., :3] + video_rgb * (1.0 - fb[..., 3:4]), 0.0, 1.0)
    return comp_rgb, fb


def run_step4_blend_simulation(set_dirs: list[Path], title_img: Image.Image, out_dir: Path) -> None:
    layers = build_synthetic_main_menu_ui_layers(title_img)

    # Test against bright & mid-tone real 16:9 menu frames (set03 classical + set06 empire + all 14 average)
    mad_lines = [
        "=== AG05 N11.2 STEP 4: GL BLEND FORMULA vs ANDROID PREMULTIPLIED WINDOW COMPOSITION PIXEL MAD REPORT ===",
        f"Logical Canvas: {LOGICAL_W}x{LOGICAL_H} (16:9 DEVICE_PHONE), glClearColor=(0, 0, 0, 0)",
        "Formula A (Actual Stock GL): glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA) -> FB_A = srcA*srcA + dstA*(1-srcA)",
        "Formula B (Expected Correct): glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA) -> FB_A = srcA + dstA*(1-srcA)",
        "Android SurfaceFlinger Composition (Premultiplied OVER): Out_RGB = clamp(FB_RGB + Video_RGB * (1 - FB_A), 0, 1)",
        "",
        "--- [1] Analytic Single-Layer Error Proof (Analytical & Pixel-Verified) ---",
        "For 1 semi-transparent UI layer (Cs, As) drawn over cleared (0,0,0,0) framebuffer:",
        "  Stock GL writes   : FB_RGB = Cs * As,  FB_A = As^2",
        "  Correct GL writes : FB_RGB = Cs * As,  FB_A = As",
        "  SurfaceFlinger error: Delta_RGB = Out_actual - Out_expected = Video_RGB * (As - As^2) = Video_RGB * As * (1 - As)",
        "  Peak error occurs at As = 0.50: Video_RGB leaks +25.0% extra brightness (+63.75 / 255 on white background)!",
        "  For 2 overlapping semi-transparent layers (e.g. button alpha=0.55 + highlight alpha=0.45):",
        "    Correct FB_A = 0.55 + 0.45*(1-0.55) = 0.7525; Stock unseparated FB_A = 0.55*(1-0.45)*0.55 + 0.45^2 = 0.3689 (error ΔA = -0.3836 -> +38.4% excess video bleed!).",
        "",
        "--- [2] Per-Set Pixel Mean Absolute Difference (MAD in 0..255 RGB units) Across All 14 First-Frame Artworks ---",
        f"{'SET_ID':<32} {'FULL_FRAME_MAD':>15} {'SEMI_UI_MAD':>14} {'BTN_ALPHA50_MAD':>17} {'TITLE_FRINGE_MAD':>18} {'MAX_ABS_DIFF':>14}",
    ]

    # Mask definitions
    # Semi-transparent pixels: where expected FB_A is in (0.01, 0.99)
    dummy_vid = np.zeros((LOGICAL_H, LOGICAL_W, 3), dtype=np.float32)
    _, fb_ref = sim_gl_and_surfaceflinger(dummy_vid, layers, separate_alpha=True)
    ref_a = fb_ref[..., 3]
    semi_mask = (ref_a > 0.01) & (ref_a < 0.99)

    y0 = LOGICAL_H - 34 - 470
    btn50_mask = np.zeros((LOGICAL_H, LOGICAL_W), dtype=bool)
    btn50_mask[y0 + 80 : y0 + 150, LOGICAL_W - 370 : LOGICAL_W - 16] = True  # button #2 (alpha=0.50)

    title_fringe_mask = np.zeros((LOGICAL_H, LOGICAL_W), dtype=bool)
    title_fringe_mask[TITLE_Y : TITLE_Y + TITLE_H, TITLE_X : TITLE_X + TITLE_W] = True
    title_fringe_mask &= (ref_a >= 0.05) & (ref_a <= 0.95)

    showcase_panels = []
    all_semi_mads = []
    all_btn50_mads = []

    for idx, sdir in enumerate(set_dirs, 1):
        img_file = sorted(sdir.glob("*.png"))[0]
        vid_im = Image.open(img_file).convert("RGB").resize((LOGICAL_W, LOGICAL_H), Image.Resampling.LANCZOS)
        vid_arr = np.asarray(vid_im, dtype=np.float32) / 255.0

        comp_actual, _ = sim_gl_and_surfaceflinger(vid_arr, layers, separate_alpha=False)
        comp_expect, _ = sim_gl_and_surfaceflinger(vid_arr, layers, separate_alpha=True)

        diff_255 = np.abs(comp_actual - comp_expect) * 255.0
        full_mad = float(diff_255.mean())
        semi_mad = float(diff_255[semi_mask].mean())
        btn50_mad = float(diff_255[btn50_mask].mean())
        fringe_mad = float(diff_255[title_fringe_mask].mean())
        max_diff = float(diff_255.max())

        all_semi_mads.append(semi_mad)
        all_btn50_mads.append(btn50_mad)
        sname = sdir.name[:30]
        mad_lines.append(
            f"{sname:<32} {full_mad:>15.3f} {semi_mad:>14.3f} {btn50_mad:>17.3f} {fringe_mad:>18.3f} {max_diff:>14.2f}"
        )

        if idx in (3, 6):  # Classical Greece (bright sky/sea) & Roman Empire (warm architecture)
            act_im = Image.fromarray(np.round(comp_actual * 255.0).astype(np.uint8))
            exp_im = Image.fromarray(np.round(comp_expect * 255.0).astype(np.uint8))
            heat_im = Image.fromarray(np.clip(np.round(diff_255 * 4.0), 0, 255).astype(np.uint8))
            ascii_tag = "_".join(sdir.name.split("_")[:2])
            showcase_panels.append((ascii_tag, exp_im, act_im, heat_im, semi_mad, btn50_mad))

    mad_lines.append("")
    mad_lines.append(
        f"14-SET MEAN: Semi-transparent UI MAD = {np.mean(all_semi_mads):.3f} / 255 "
        f"(Button alpha=0.50 region MAD = {np.mean(all_btn50_mads):.3f} / 255)"
    )

    # Save visual side-by-side comparison sheet (3 columns x 2 showcase sets, scaled to 666x375 per tile -> 2030x830)
    tw, th = 666, 375
    sheet = Image.new("RGB", (tw * 3 + 40, (th + 42) * len(showcase_panels) + 20), (20, 18, 15))
    ds = ImageDraw.Draw(sheet)
    for row_i, (sname, exp_im, act_im, heat_im, smad, bmad) in enumerate(showcase_panels):
        y_top = 12 + row_i * (th + 42)
        titles = [
            f"[Expected: glBlendFuncSeparate] {sname}",
            f"[Stock GL: SRC_ALPHA, 1-SRC_ALPHA] (UI MAD={smad:.1f}, BtnMAD={bmad:.1f})",
            "[|Actual - Expected| x 4 Difference Heatmap]",
        ]
        for col_i, (tile, cap) in enumerate(zip((exp_im, act_im, heat_im), titles)):
            x_left = 10 + col_i * (tw + 10)
            ds.text((x_left + 4, y_top), cap, fill=(228, 199, 141))
            sheet.paste(tile.resize((tw, th), Image.Resampling.LANCZOS), (x_left, y_top + 22))

    sheet.save(out_dir / "AG05_N11_blend_compare.png")
    (out_dir / "AG05_N11_blend_mad_report.txt").write_text("\n".join(mad_lines) + "\n", encoding="utf-8")


def run_step5_title_overlays(set_dirs: list[Path], title_img: Image.Image, out_dir: Path) -> None:
    report = [
        "=== AG05 N11.2 STEP 5 & N12.3: img_title (763x351, scale=1.0) OVERLAY ON 14 MENU FIRST-FRAME ARTWORKS ===",
        f"16:9 Logical Canvas     : {LOGICAL_W} x {LOGICAL_H} (ew:0x16a52c / 0x1dcb8c DEVICE_PHONE)",
        f"img_title Widget Box    : pos=({TITLE_X}, {TITLE_Y}), size={TITLE_W}x{TITLE_H} -> screen ({TITLE_X},{TITLE_Y})..({TITLE_X+TITLE_W},{TITLE_Y+TITLE_H}) [3.0%..60.3% W, 2.4%..49.2% H]",
        f"img_title Visible Box   : local {VIS_BOX} -> screen ({TITLE_X+VIS_BOX[0]},{TITLE_Y+VIS_BOX[1]})..({TITLE_X+VIS_BOX[2]},{TITLE_Y+VIS_BOX[3]}) = (86,42)..(706,279) [6.5%..53.0% W, 5.6%..37.2% H]",
        f"Gemini V4 Safe Zone Ref : Top-Left 40.0% W x 33.0% H -> screen (0,0)..(533,248) (img_title visible box exceeds V4 right by +173 px [+13.0% W] and bottom by +31 px [+4.2% H])",
        "",
        f"{'SET':<4} {'ERA_DIR':<34} {'SOURCE_SIZE':<11} {'VIS_BOX_MEAN_LUMA':>18} {'VIS_BOX_EDGE_ENERGY':>20} {'RATIO_VS_FULL_EDGE':>19} {'OUTSIDE_V4_EDGE_RATIO':>22}",
    ]

    # Precompute alpha mask of actual non-transparent ANANKE title pixels on 1332x750
    title_layer = Image.new("RGBA", (LOGICAL_W, LOGICAL_H), (0, 0, 0, 0))
    title_layer.paste(title_img, (TITLE_X, TITLE_Y))

    vx0, vy0 = TITLE_X + VIS_BOX[0], TITLE_Y + VIS_BOX[1]  # 86, 42
    vx1, vy1 = TITLE_X + VIS_BOX[2], TITLE_Y + VIS_BOX[3]  # 706, 279
    v4_x1, v4_y1 = int(round(LOGICAL_W * 0.40)), int(round(LOGICAL_H * 0.33))  # 533, 248

    thumbs = []
    for idx, sdir in enumerate(set_dirs, 1):
        img_file = sorted(sdir.glob("*.png"))[0]
        src_im = Image.open(img_file).convert("RGBA")
        orig_sz = f"{src_im.width}x{src_im.height}"
        bg_16_9 = src_im.resize((LOGICAL_W, LOGICAL_H), Image.Resampling.LANCZOS)

        # Compute luma and Sobel-like gradient energy in visible title box vs full image and in the overflow zone (x:533..706 or y:248..279)
        rgb = np.asarray(bg_16_9.convert("RGB"), dtype=np.float32)
        luma = 0.299 * rgb[..., 0] + 0.587 * rgb[..., 1] + 0.114 * rgb[..., 2]
        gx = np.abs(np.diff(luma, axis=1, prepend=luma[:, :1]))
        gy = np.abs(np.diff(luma, axis=0, prepend=luma[:1, :]))
        grad = np.hypot(gx, gy)

        full_edge = float(grad.mean())
        vis_luma = float(luma[vy0:vy1, vx0:vx1].mean())
        vis_edge = float(grad[vy0:vy1, vx0:vx1].mean())

        overflow_mask = np.zeros_like(luma, dtype=bool)
        overflow_mask[vy0:vy1, vx0:vx1] = True
        overflow_mask[:v4_y1, :v4_x1] = False
        ov_edge = float(grad[overflow_mask].mean())

        report.append(
            f"{idx:02d}   {sdir.name:<34} {orig_sz:<11} {vis_luma:>18.1f} {vis_edge:>20.2f} "
            f"{(vis_edge / max(full_edge, 1e-6)):>18.2f}x {(ov_edge / max(full_edge, 1e-6)):>21.2f}x"
        )

        # Composite title + subtle guide outlines for engineering inspection
        comp = bg_16_9.copy()
        comp.alpha_composite(title_layer)
        guides = Image.new("RGBA", (LOGICAL_W, LOGICAL_H), (0, 0, 0, 0))
        dg = ImageDraw.Draw(guides)
        # Green dashed/thin box = Gemini V4 40%x33% (0,0)-(533,248)
        dg.rectangle([0, 0, v4_x1, v4_y1], outline=(80, 220, 120, 170), width=2)
        # Gold box = Actual img_title visible box (86,42)-(706,279) [53.0% x 37.2%]
        dg.rectangle([vx0, vy0, vx1, vy1], outline=(235, 195, 110, 220), width=2)
        # Subtle right gbox_modes box (962, 246)-(1332, 716)
        dg.rectangle([LOGICAL_W - 370, LOGICAL_H - 34 - 470, LOGICAL_W - 1, LOGICAL_H - 34], outline=(180, 160, 130, 130), width=2)
        comp.alpha_composite(guides)

        out_single = out_dir / f"AG05_N11_title_overlay_set{idx:02d}.png"
        comp.convert("RGB").save(out_single)
        thumbs.append((f"Set {idx:02d}: {sdir.name.split('_')[1]}", comp.convert("RGB")))

    # Build 2 columns x 7 rows contact sheet (each thumb 640x360 -> 1310 x 2750)
    cw, ch = 640, 360
    grid = Image.new("RGB", (cw * 2 + 30, (ch + 32) * 7 + 20), (20, 18, 15))
    dgrid = ImageDraw.Draw(grid)
    for i, (label, im) in enumerate(thumbs):
        r, c = divmod(i, 2)
        x = 10 + c * (cw + 10)
        y = 10 + r * (ch + 32)
        dgrid.text((x + 4, y), f"{label}  [Gold=img_title (86,42)-(706,279) | Green=V4 40%x33%]", fill=(228, 199, 141))
        grid.paste(im.resize((cw, ch), Image.Resampling.LANCZOS), (x, y + 20))

    grid.save(out_dir / "AG05_N11_title_overlay_14sets_grid.png")
    (out_dir / "AG05_N11_title_overlay_report.txt").write_text("\n".join(report) + "\n", encoding="utf-8")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--menu-root", type=Path, default=ROOT / "vendor/grok_v2/C2_主菜单精修")
    ap.add_argument("--logo", type=Path, default=ROOT / "vendor/ag04_refs/ref_pack/ANANKE_美术参考包_01/logo/ANANKE_logo.png")
    ap.add_argument("--out-dir", type=Path, default=ROOT / "reports/offline")
    args = ap.parse_args()

    args.out_dir.mkdir(parents=True, exist_ok=True)
    set_dirs = sorted(p for p in args.menu_root.glob("[0-9][0-9]_*") if p.is_dir())
    if len(set_dirs) != 14:
        raise RuntimeError(f"Expected 14 menu set directories under {args.menu_root}, got {len(set_dirs)}")

    title_img = build_ananke_title_763x351(args.logo)
    title_img.save(args.out_dir / "AG05_N12_ananke_title_lockup_763x351_preview.png")

    run_step4_blend_simulation(set_dirs, title_img, args.out_dir)
    run_step5_title_overlays(set_dirs, title_img, args.out_dir)
    print("Successfully generated Step 4 blend MAD simulation and Step 5 14-set title overlays in", args.out_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
