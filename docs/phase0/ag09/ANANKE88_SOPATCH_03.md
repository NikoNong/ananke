# ANANKE88_SOPATCH_03：地图层朝向箭头与背后 3 格高亮轻量覆层钩子

<!-- ANANKE88 SO-PATCH 03 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 03`（补丁③）
- **标题**：`CEMap::Render` 地面轮廓层末尾轻量覆层钩子（只读 `0x01f32000` `'FACE'` 缓冲区绘制朝向箭头与背后 3 格高亮）。

## 2. 地址范围（虚拟地址与文件偏移）
1. **地图层渲染钩子入口（4 字节 / 1 条指令）**：
   - `vaddr`：`0x001b9694..0x001b9698`
   - `file_off`：`0x001b9694..0x001b9698`
   - 所属可执行段：`LOAD[vaddr 0x00000000..0x00897090, file_off 0x00000000..0x00897090, RX]`
2. **覆层绘制代码洞（420 字节 / 105 条指令）**：
   - `vaddr`：`0x01f18000..0x01f181a4`
   - `file_off`：`0x01990000..0x019901a4`
   - 所属可执行段：`LOAD[vaddr 0x01f10000..0x01f30000, file_off 0x01988000..0x019a8000, RX]`
3. **只读共享缓冲区（不改 `.so` 文件字节，运行期 R+W `.bss` 页）**：
   - `vaddr`：`0x01f32000..0x01f33000`（`4,096` 字节，代码洞单帧钳位上限 `0x1fc = 508` 条 8 字节绘制项），所属段：`LOAD[vaddr 0x01f30000..0x01f34000, file_off 0x019a8000..0x019ac000, RW]`。

## 3. 改动目的、`[CLayerOutline+0x70]` 来源与状态证明及 Lua 写接口（对应工单 05 `N6.2`–`N6.5`、补充工单 09 `N1.5.1`–`N1.5.4`）
- **改动目的**：在 `CEMap::Render` 完成地面高亮层（`[CEMap+0x38]` `CLayerOutline`）后、进入单位层（`[CEMap+0x48]`）前，只读扫描 Lua 写入 `ew_base + 0x01f32000` 的 `'FACE'`（`0x46414345`）缓冲区，复用既有 `CAreaManager::GetAreaById`（`0x0024aa90`）与 `[CLayerOutline+0x70]` 已加载的 `boundary_inner.png` 对应 `ecSprite*` 的 `SetZ`（`0x003cfe68`）、`Render`（`0x003cff2c`）、`RenderEx`（`0x003d002c`）、`SetColor`（`0x003d1f2c`）绘制单位朝向箭头（`kind=1`，按 `dir * (pi/3)` 旋转，暖金 `0xFFE4C78D`）和背后 3 格高亮（`kind=2`，绯红半透明 `0xB0FF5040`），退出前恢复 `SetColor(sprite, 0xFFFFFFFF, -1)` 并补执行原指令 `ldr x0, [x19, #0x48]` 返回 `0x001b9698`。
- **`[CLayerOutline + 0x70]` 为 `"boundary_inner.png"` `ecSprite*` 的四段式证据（`N1.5.1`，`reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt:7-19`）**：
  在构造函数 `CLayerOutline::CLayerOutline`（`0x001e2548..0x001e263c`）中，`0x001e25c4..0x001e25f0` 分配 `0xe0` 字节对象，加载只读段 `vaddr 0x006ea004`（`file_off 0x006ea004`）处的字符串 `"boundary_inner.png"` 纹理，调用 `ecSprite::ecSprite`（`0x003cf98c`）构造精灵并写入 `[x19 + 0x70]`：
  - `ew vaddr 0x001e25c4 | file_off 0x001e25c4 | raw_le e00b1b32 | mov w0, #0xe0`
  - `ew vaddr 0x001e25c8 | file_off 0x001e25c8 | raw_le 46dafd97 | bl #0x158ee0`
  - `ew vaddr 0x001e25cc | file_off 0x001e25cc | raw_le f40300aa | mov x20, x0`
  - `ew vaddr 0x001e25d0 | file_off 0x001e25d0 | raw_le 600a40f9 | ldr x0, [x19, #0x10]`
  - `ew vaddr 0x001e25d4 | file_off 0x001e25d4 | raw_le 41280090 | adrp x1, #0x6ea000`
  - `ew vaddr 0x001e25d8 | file_off 0x001e25d8 | raw_le 21100091 | add x1, x1, #4`
  - `ew vaddr 0x001e25dc | file_off 0x001e25dc | raw_le 60920194 | bl #0x246f5c`
  - `ew vaddr 0x001e25e0 | file_off 0x001e25e0 | raw_le e10300aa | mov x1, x0`
  - `ew vaddr 0x001e25e4 | file_off 0x001e25e4 | raw_le e00314aa | mov x0, x20`
  - `ew vaddr 0x001e25e8 | file_off 0x001e25e8 | raw_le e2031f2a | mov w2, wzr`
  - `ew vaddr 0x001e25ec | file_off 0x001e25ec | raw_le e8b40794 | bl #0x3cf98c`
  - `ew vaddr 0x001e25f0 | file_off 0x001e25f0 | raw_le 743a00f9 | str x20, [x19, #0x70]`
- **原版高亮层每次绘制前重设全部顶点 Z 与颜色、不受 `SetZ`/`SetColor` 影响的四段式证据（`N1.5.2`，`reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt:21-72`）**：
  1. `CLayerOutline::Render`（`0x001e2d8c`）在 `0x001e2df4..0x001e2dfc` **仅从 `[this + 0x70]` 读取 `+0x18` 处的 GL 纹理句柄**传给 `ecGraphics::SetTexture`（`0x001735bc`），全程不读取 `ecSprite` 内部四顶点缓存的 Z（`+0x38/+0x58/+0x70/+0x88/+0xa0`）或颜色（`+0x5c/+0x74/+0x8c/+0xa4`）：
     - `ew vaddr 0x001e2df4 | file_off 0x001e2df4 | raw_le 683a40f9 | ldr x8, [x19, #0x70]`
     - `ew vaddr 0x001e2df8 | file_off 0x001e2df8 | raw_le 010d40f9 | ldr x1, [x8, #0x18]`
     - `ew vaddr 0x001e2dfc | file_off 0x001e2dfc | raw_le f041fe97 | bl #0x1735bc`
  2. 原版高亮层绘制每一片六边扇形边缘时调用 `CLayerOutline::DrawWedge`（`0x001e3090`），在每次调用 `ecGraphics::RenderTri`（`0x00174cf4`）前，固定通过 3 条 `stp wzr, w3, ...` 指令将自身内联三顶点 `ecTri`（`[this + 0x28..0x68]`）全部 3 个顶点的 **`Z` 重设为 `0.0f`（`wzr`）、`color` 重设为当前国家轮廓色 `w3`**：
     - `ew vaddr 0x001e30a4 | file_off 0x001e30a4 | raw_le 1f0c0629 | stp wzr, w3, [x0, #0x30]`
     - `ew vaddr 0x001e30a8 | file_off 0x001e30a8 | raw_le 1f0c0929 | stp wzr, w3, [x0, #0x48]`
     - `ew vaddr 0x001e30ac | file_off 0x001e30ac | raw_le 1f0c0c29 | stp wzr, w3, [x0, #0x60]`
     - `ew vaddr 0x001e3140 | file_off 0x001e3140 | raw_le ed46fe97 | bl #0x174cf4`
  3. 此外代码洞末尾 `0x01f18164..0x01f18170` 已将 `sprite` 顶点色恢复为 `0xFFFFFFFF`。实跑 `1,200` 例非空帧接下一帧原版 `CLayerOutline::Render`（累计 `21,086` 次 `RenderTri`）逐顶点 `(Z, color, X, Y, U, V)` 比对不一致数为 `0`（见 `reports/offline/AG09_N1_5_nonempty_1000_unicorn.log:17-30`），故补丁③代码洞字节无需改动。
- **Lua 写入 `ew_base + 0x01f32000` `'FACE'` 缓冲区的 `libgreenbox.so` 接口与行号（`N1.5.4`，`reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt:93-138`）**：
  - Lua 模块与行号：`src/lua/ananke88_facing_overlay.lua:27-39`（调用 `Lua_LoadELFMemoryBase("libeuropean-war-6w.so")` 解析 `ew_base + 0x01f32000`）、`src/lua/ananke88_facing_overlay.lua:56-98`（调用 `Lua_WritePointerOperation_uint32t(buf_base, off, val)` 先置 `count=0`、逐项写 `area_id` 与 `kind | (dir << 8)`，最后写魔数 `0x46414345` 与总项数）。
  - `Lua_LoadELFMemoryBase`（字符串位于 `gb 0x0004b6df`）：注册点 `gb 0x000fe128..0x000fe140`，核心实现 `gb 0x001067f0..0x00106804`：
    - `gb vaddr 0x000fe134 | file_off 0x000fe134 | raw_le 61faffb0 | adrp x1, #0x4b000`
    - `gb vaddr 0x000fe138 | file_off 0x000fe138 | raw_le 217c1b91 | add x1, x1, #0x6df`
    - `gb vaddr 0x000fe13c | file_off 0x000fe13c | raw_le e00313aa | mov x0, x19`
    - `gb vaddr 0x000fe140 | file_off 0x000fe140 | raw_le ad10ff97 | bl #0xc23f4`
    - `gb vaddr 0x001067f0 | file_off 0x001067f0 | raw_le fd7bbfa9 | stp x29, x30, [sp, #-0x10]!`
    - `gb vaddr 0x001067f4 | file_off 0x001067f4 | raw_le fd030091 | mov x29, sp`
    - `gb vaddr 0x001067f8 | file_off 0x001067f8 | raw_le d40b0094 | bl #0x109748`
    - `gb vaddr 0x001067fc | file_off 0x001067fc | raw_le 00dc4092 | and x0, x0, #0xffffffffffffff`
    - `gb vaddr 0x00106800 | file_off 0x00106800 | raw_le fd7bc1a8 | ldp x29, x30, [sp], #0x10`
    - `gb vaddr 0x00106804 | file_off 0x00106804 | raw_le c0035fd6 | ret`
  - `Lua_WritePointerOperation_uint32t`（字符串位于 `gb 0x00055b3d`）：注册点 `gb 0x000fa7fc..0x000fa818`，Lua 包装入口 `gb 0x00102aa8..0x00102af8`，底层 32 位写入指令 `gb 0x00102a94` → `gb 0x00109a10`：
    - `gb vaddr 0x000fa7fc | file_off 0x000fa7fc | raw_le 61150410 | adr x1, #0x102aa8`
    - `gb vaddr 0x000fa800 | file_off 0x000fa800 | raw_le e00314aa | mov x0, x20`
    - `gb vaddr 0x000fa804 | file_off 0x000fa804 | raw_le 42008052 | mov w2, #2`
    - `gb vaddr 0x000fa808 | file_off 0x000fa808 | raw_le 561cff97 | bl #0xc1960`
    - `gb vaddr 0x000fa80c | file_off 0x000fa80c | raw_le c1fafff0 | adrp x1, #0x55000`
    - `gb vaddr 0x000fa810 | file_off 0x000fa810 | raw_le 21f42c91 | add x1, x1, #0xb3d`
    - `gb vaddr 0x000fa814 | file_off 0x000fa814 | raw_le e00314aa | mov x0, x20`
    - `gb vaddr 0x000fa818 | file_off 0x000fa818 | raw_le f71eff97 | bl #0xc23f4`
    - `gb vaddr 0x00102aa8 | file_off 0x00102aa8 | raw_le 1f2003d5 | nop`
    - `gb vaddr 0x00102aac | file_off 0x00102aac | raw_le 41000010 | adr x1, #0x102ab4`
    - `gb vaddr 0x00102ab0 | file_off 0x00102ab0 | raw_le 83fcff17 | b #0x101cbc`
    - `gb vaddr 0x00102ab4 | file_off 0x00102ab4 | raw_le ff4301d1 | sub sp, sp, #0x50`
    - `gb vaddr 0x00102af8 | file_off 0x00102af8 | raw_le 18000094 | bl #0x102b58`
    - `gb vaddr 0x00109a10 | file_off 0x00109a10 | raw_le 026821b8 | str w2, [x0, x1]`
    - `gb vaddr 0x00109a14 | file_off 0x00109a14 | raw_le c0035fd6 | ret`

## 4. 改前字节和改后字节（十六进制）
- **钩子点 `vaddr 0x001b9694`（`file_off 0x001b9694`，4 字节）**：
  - 改前：`602640f9`
  - 改后：`5b7a7514`
- **代码洞 `vaddr 0x01f18000..0x01f181a4`（`file_off 0x01990000..0x019901a4`，420 字节）**：
  - 改前：420 字节全 `00`（`00` × 420）
  - 改后：`c80000d009294029ab6888522bc8a8723f010b6b410c00542a0c00340b0940b96b050072c00b0054ff4302d1fd7b00a9f35301a9f55b02a9f76303a9f96b04a9e827056dea2f066dec37076dee3f086d893f80525f01096b5691891af8030b2a15410091681e40f9680800b4143940f9340800b479f240f9f90700b4e00314aae003271e79df9297fa031f2a5f03166ba2060054a15ec1285a070011e81e00121f050071a00000541f09007101ffff54f8fe0f3605000014b8fe0736e93e08533f15007148feff54e00319aa71ca8c97e0fdffb408504039a8fdff3408a441290801221e2901221ee81e00121f09007160020054e00314aaa1f1985281fcbf72020080128ae79297e93e08532201231e48528152c8f0a7720301271e4208231e0041201e2141201e03102e1e04102e1ee00314aabedf9297d5ffff17e00314aa01088a52e11fb6720200801278e792970041201e2141201ee00314aa74df9297cbffff17e00314aa01008012020080126fe79297ee3f486dec37476dea2f466de827456df96b44a9f76343a9f55b42a9f35341a9fd7b40a9ff430291602640f93e858a17`

## 5. 改前和改后的反汇编对比（Capstone 逐条指令）

| vaddr | file_off | 改前原始 4 字节 (小端) | 改前反汇编 (Capstone) | 改后 4 字节 (小端) | 改后反汇编 (Capstone) | 补丁 |
|---|---|---|---|---|---|---|
| `0x001b9694` | `0x001b9694` | `602640f9` | `ldr x0, [x19, #0x48]` | `5b7a7514` | `b #0x1f18000` | ③ |
| `0x01f18000` | `0x01990000` | `00000000` | `udf #0` | `c80000d0` | `adrp x8, #0x1f32000` | ③ |
| `0x01f18004` | `0x01990004` | `00000000` | `udf #0` | `09294029` | `ldp w9, w10, [x8]` | ③ |
| `0x01f18008` | `0x01990008` | `00000000` | `udf #0` | `ab688852` | `mov w11, #0x4345` | ③ |
| `0x01f1800c` | `0x0199000c` | `00000000` | `udf #0` | `2bc8a872` | `movk w11, #0x4641, lsl #16` | ③ |
| `0x01f18010` | `0x01990010` | `00000000` | `udf #0` | `3f010b6b` | `cmp w9, w11` | ③ |
| `0x01f18014` | `0x01990014` | `00000000` | `udf #0` | `410c0054` | `b.ne #0x1f1819c` | ③ |
| `0x01f18018` | `0x01990018` | `00000000` | `udf #0` | `2a0c0034` | `cbz w10, #0x1f1819c` | ③ |
| `0x01f1801c` | `0x0199001c` | `00000000` | `udf #0` | `0b0940b9` | `ldr w11, [x8, #8]` | ③ |
| `0x01f18020` | `0x01990020` | `00000000` | `udf #0` | `6b050072` | `ands w11, w11, #3` | ③ |
| `0x01f18024` | `0x01990024` | `00000000` | `udf #0` | `c00b0054` | `b.eq #0x1f1819c` | ③ |
| `0x01f18028` | `0x01990028` | `00000000` | `udf #0` | `ff4302d1` | `sub sp, sp, #0x90` | ③ |
| `0x01f1802c` | `0x0199002c` | `00000000` | `udf #0` | `fd7b00a9` | `stp x29, x30, [sp]` | ③ |
| `0x01f18030` | `0x01990030` | `00000000` | `udf #0` | `f35301a9` | `stp x19, x20, [sp, #0x10]` | ③ |
| `0x01f18034` | `0x01990034` | `00000000` | `udf #0` | `f55b02a9` | `stp x21, x22, [sp, #0x20]` | ③ |
| `0x01f18038` | `0x01990038` | `00000000` | `udf #0` | `f76303a9` | `stp x23, x24, [sp, #0x30]` | ③ |
| `0x01f1803c` | `0x0199003c` | `00000000` | `udf #0` | `f96b04a9` | `stp x25, x26, [sp, #0x40]` | ③ |
| `0x01f18040` | `0x01990040` | `00000000` | `udf #0` | `e827056d` | `stp d8, d9, [sp, #0x50]` | ③ |
| `0x01f18044` | `0x01990044` | `00000000` | `udf #0` | `ea2f066d` | `stp d10, d11, [sp, #0x60]` | ③ |
| `0x01f18048` | `0x01990048` | `00000000` | `udf #0` | `ec37076d` | `stp d12, d13, [sp, #0x70]` | ③ |
| `0x01f1804c` | `0x0199004c` | `00000000` | `udf #0` | `ee3f086d` | `stp d14, d15, [sp, #0x80]` | ③ |
| `0x01f18050` | `0x01990050` | `00000000` | `udf #0` | `893f8052` | `mov w9, #0x1fc` | ③ |
| `0x01f18054` | `0x01990054` | `00000000` | `udf #0` | `5f01096b` | `cmp w10, w9` | ③ |
| `0x01f18058` | `0x01990058` | `00000000` | `udf #0` | `5691891a` | `csel w22, w10, w9, ls` | ③ |
| `0x01f1805c` | `0x0199005c` | `00000000` | `udf #0` | `f8030b2a` | `mov w24, w11` | ③ |
| `0x01f18060` | `0x01990060` | `00000000` | `udf #0` | `15410091` | `add x21, x8, #0x10` | ③ |
| `0x01f18064` | `0x01990064` | `00000000` | `udf #0` | `681e40f9` | `ldr x8, [x19, #0x38]` | ③ |
| `0x01f18068` | `0x01990068` | `00000000` | `udf #0` | `680800b4` | `cbz x8, #0x1f18174` | ③ |
| `0x01f1806c` | `0x0199006c` | `00000000` | `udf #0` | `143940f9` | `ldr x20, [x8, #0x70]` | ③ |
| `0x01f18070` | `0x01990070` | `00000000` | `udf #0` | `340800b4` | `cbz x20, #0x1f18174` | ③ |
| `0x01f18074` | `0x01990074` | `00000000` | `udf #0` | `79f240f9` | `ldr x25, [x19, #0x1e0]` | ③ |
| `0x01f18078` | `0x01990078` | `00000000` | `udf #0` | `f90700b4` | `cbz x25, #0x1f18174` | ③ |
| `0x01f1807c` | `0x0199007c` | `00000000` | `udf #0` | `e00314aa` | `mov x0, x20` | ③ |
| `0x01f18080` | `0x01990080` | `00000000` | `udf #0` | `e003271e` | `fmov s0, wzr` | ③ |
| `0x01f18084` | `0x01990084` | `00000000` | `udf #0` | `79df9297` | `bl #0x3cfe68` | ③ |
| `0x01f18088` | `0x01990088` | `00000000` | `udf #0` | `fa031f2a` | `mov w26, wzr` | ③ |
| `0x01f1808c` | `0x0199008c` | `00000000` | `udf #0` | `5f03166b` | `cmp w26, w22` | ③ |
| `0x01f18090` | `0x01990090` | `00000000` | `udf #0` | `a2060054` | `b.hs #0x1f18164` | ③ |
| `0x01f18094` | `0x01990094` | `00000000` | `udf #0` | `a15ec128` | `ldp w1, w23, [x21], #8` | ③ |
| `0x01f18098` | `0x01990098` | `00000000` | `udf #0` | `5a070011` | `add w26, w26, #1` | ③ |
| `0x01f1809c` | `0x0199009c` | `00000000` | `udf #0` | `e81e0012` | `and w8, w23, #0xff` | ③ |
| `0x01f180a0` | `0x019900a0` | `00000000` | `udf #0` | `1f050071` | `cmp w8, #1` | ③ |
| `0x01f180a4` | `0x019900a4` | `00000000` | `udf #0` | `a0000054` | `b.eq #0x1f180b8` | ③ |
| `0x01f180a8` | `0x019900a8` | `00000000` | `udf #0` | `1f090071` | `cmp w8, #2` | ③ |
| `0x01f180ac` | `0x019900ac` | `00000000` | `udf #0` | `01ffff54` | `b.ne #0x1f1808c` | ③ |
| `0x01f180b0` | `0x019900b0` | `00000000` | `udf #0` | `f8fe0f36` | `tbz w24, #1, #0x1f1808c` | ③ |
| `0x01f180b4` | `0x019900b4` | `00000000` | `udf #0` | `05000014` | `b #0x1f180c8` | ③ |
| `0x01f180b8` | `0x019900b8` | `00000000` | `udf #0` | `b8fe0736` | `tbz w24, #0, #0x1f1808c` | ③ |
| `0x01f180bc` | `0x019900bc` | `00000000` | `udf #0` | `e93e0853` | `ubfx w9, w23, #8, #8` | ③ |
| `0x01f180c0` | `0x019900c0` | `00000000` | `udf #0` | `3f150071` | `cmp w9, #5` | ③ |
| `0x01f180c4` | `0x019900c4` | `00000000` | `udf #0` | `48feff54` | `b.hi #0x1f1808c` | ③ |
| `0x01f180c8` | `0x019900c8` | `00000000` | `udf #0` | `e00319aa` | `mov x0, x25` | ③ |
| `0x01f180cc` | `0x019900cc` | `00000000` | `udf #0` | `71ca8c97` | `bl #0x24aa90` | ③ |
| `0x01f180d0` | `0x019900d0` | `00000000` | `udf #0` | `e0fdffb4` | `cbz x0, #0x1f1808c` | ③ |
| `0x01f180d4` | `0x019900d4` | `00000000` | `udf #0` | `08504039` | `ldrb w8, [x0, #0x14]` | ③ |
| `0x01f180d8` | `0x019900d8` | `00000000` | `udf #0` | `a8fdff34` | `cbz w8, #0x1f1808c` | ③ |
| `0x01f180dc` | `0x019900dc` | `00000000` | `udf #0` | `08a44129` | `ldp w8, w9, [x0, #0xc]` | ③ |
| `0x01f180e0` | `0x019900e0` | `00000000` | `udf #0` | `0801221e` | `scvtf s8, w8` | ③ |
| `0x01f180e4` | `0x019900e4` | `00000000` | `udf #0` | `2901221e` | `scvtf s9, w9` | ③ |
| `0x01f180e8` | `0x019900e8` | `00000000` | `udf #0` | `e81e0012` | `and w8, w23, #0xff` | ③ |
| `0x01f180ec` | `0x019900ec` | `00000000` | `udf #0` | `1f090071` | `cmp w8, #2` | ③ |
| `0x01f180f0` | `0x019900f0` | `00000000` | `udf #0` | `60020054` | `b.eq #0x1f1813c` | ③ |
| `0x01f180f4` | `0x019900f4` | `00000000` | `udf #0` | `e00314aa` | `mov x0, x20` | ③ |
| `0x01f180f8` | `0x019900f8` | `00000000` | `udf #0` | `a1f19852` | `mov w1, #0xc78d` | ③ |
| `0x01f180fc` | `0x019900fc` | `00000000` | `udf #0` | `81fcbf72` | `movk w1, #0xffe4, lsl #16` | ③ |
| `0x01f18100` | `0x01990100` | `00000000` | `udf #0` | `02008012` | `mov w2, #-1` | ③ |
| `0x01f18104` | `0x01990104` | `00000000` | `udf #0` | `8ae79297` | `bl #0x3d1f2c` | ③ |
| `0x01f18108` | `0x01990108` | `00000000` | `udf #0` | `e93e0853` | `ubfx w9, w23, #8, #8` | ③ |
| `0x01f1810c` | `0x0199010c` | `00000000` | `udf #0` | `2201231e` | `ucvtf s2, w9` | ③ |
| `0x01f18110` | `0x01990110` | `00000000` | `udf #0` | `48528152` | `mov w8, #0xa92` | ③ |
| `0x01f18114` | `0x01990114` | `00000000` | `udf #0` | `c8f0a772` | `movk w8, #0x3f86, lsl #16` | ③ |
| `0x01f18118` | `0x01990118` | `00000000` | `udf #0` | `0301271e` | `fmov s3, w8` | ③ |
| `0x01f1811c` | `0x0199011c` | `00000000` | `udf #0` | `4208231e` | `fmul s2, s2, s3` | ③ |
| `0x01f18120` | `0x01990120` | `00000000` | `udf #0` | `0041201e` | `fmov s0, s8` | ③ |
| `0x01f18124` | `0x01990124` | `00000000` | `udf #0` | `2141201e` | `fmov s1, s9` | ③ |
| `0x01f18128` | `0x01990128` | `00000000` | `udf #0` | `03102e1e` | `fmov s3, #1.00000000` | ③ |
| `0x01f1812c` | `0x0199012c` | `00000000` | `udf #0` | `04102e1e` | `fmov s4, #1.00000000` | ③ |
| `0x01f18130` | `0x01990130` | `00000000` | `udf #0` | `e00314aa` | `mov x0, x20` | ③ |
| `0x01f18134` | `0x01990134` | `00000000` | `udf #0` | `bedf9297` | `bl #0x3d002c` | ③ |
| `0x01f18138` | `0x01990138` | `00000000` | `udf #0` | `d5ffff17` | `b #0x1f1808c` | ③ |
| `0x01f1813c` | `0x0199013c` | `00000000` | `udf #0` | `e00314aa` | `mov x0, x20` | ③ |
| `0x01f18140` | `0x01990140` | `00000000` | `udf #0` | `01088a52` | `mov w1, #0x5040` | ③ |
| `0x01f18144` | `0x01990144` | `00000000` | `udf #0` | `e11fb672` | `movk w1, #0xb0ff, lsl #16` | ③ |
| `0x01f18148` | `0x01990148` | `00000000` | `udf #0` | `02008012` | `mov w2, #-1` | ③ |
| `0x01f1814c` | `0x0199014c` | `00000000` | `udf #0` | `78e79297` | `bl #0x3d1f2c` | ③ |
| `0x01f18150` | `0x01990150` | `00000000` | `udf #0` | `0041201e` | `fmov s0, s8` | ③ |
| `0x01f18154` | `0x01990154` | `00000000` | `udf #0` | `2141201e` | `fmov s1, s9` | ③ |
| `0x01f18158` | `0x01990158` | `00000000` | `udf #0` | `e00314aa` | `mov x0, x20` | ③ |
| `0x01f1815c` | `0x0199015c` | `00000000` | `udf #0` | `74df9297` | `bl #0x3cff2c` | ③ |
| `0x01f18160` | `0x01990160` | `00000000` | `udf #0` | `cbffff17` | `b #0x1f1808c` | ③ |
| `0x01f18164` | `0x01990164` | `00000000` | `udf #0` | `e00314aa` | `mov x0, x20` | ③ |
| `0x01f18168` | `0x01990168` | `00000000` | `udf #0` | `01008012` | `mov w1, #-1` | ③ |
| `0x01f1816c` | `0x0199016c` | `00000000` | `udf #0` | `02008012` | `mov w2, #-1` | ③ |
| `0x01f18170` | `0x01990170` | `00000000` | `udf #0` | `6fe79297` | `bl #0x3d1f2c` | ③ |
| `0x01f18174` | `0x01990174` | `00000000` | `udf #0` | `ee3f486d` | `ldp d14, d15, [sp, #0x80]` | ③ |
| `0x01f18178` | `0x01990178` | `00000000` | `udf #0` | `ec37476d` | `ldp d12, d13, [sp, #0x70]` | ③ |
| `0x01f1817c` | `0x0199017c` | `00000000` | `udf #0` | `ea2f466d` | `ldp d10, d11, [sp, #0x60]` | ③ |
| `0x01f18180` | `0x01990180` | `00000000` | `udf #0` | `e827456d` | `ldp d8, d9, [sp, #0x50]` | ③ |
| `0x01f18184` | `0x01990184` | `00000000` | `udf #0` | `f96b44a9` | `ldp x25, x26, [sp, #0x40]` | ③ |
| `0x01f18188` | `0x01990188` | `00000000` | `udf #0` | `f76343a9` | `ldp x23, x24, [sp, #0x30]` | ③ |
| `0x01f1818c` | `0x0199018c` | `00000000` | `udf #0` | `f55b42a9` | `ldp x21, x22, [sp, #0x20]` | ③ |
| `0x01f18190` | `0x01990190` | `00000000` | `udf #0` | `f35341a9` | `ldp x19, x20, [sp, #0x10]` | ③ |
| `0x01f18194` | `0x01990194` | `00000000` | `udf #0` | `fd7b40a9` | `ldp x29, x30, [sp]` | ③ |
| `0x01f18198` | `0x01990198` | `00000000` | `udf #0` | `ff430291` | `add sp, sp, #0x90` | ③ |
| `0x01f1819c` | `0x0199019c` | `00000000` | `udf #0` | `602640f9` | `ldr x0, [x19, #0x48]` | ③ |
| `0x01f181a0` | `0x019901a0` | `00000000` | `udf #0` | `3e858a17` | `b #0x1b9698` | ③ |

## 6. 代码洞未占用五项证明（`N4.1` 第 6 项）
1. **文件内全零**：基线 `libeuropean-war-6w.so` 在 `file_off 0x01990000..0x019901a4` 共 `420/420` 字节均为 `0x00`；
2. **无重定位引用**：`.rela.dyn` / `.rela.plt` 命中数 = `0`；
3. **无跨指令分支/ADR 引用**：全库 `5322534` 条 RX 指令扫描命中数 = `0`；
4. **不在已有函数范围内**：`.dynsym`/`.symtab` 函数重叠数 = `0`，`.eh_frame` `21709` 个 FDE 重叠数 = `0`（前序最近 FDE 为 `0x006e5c64..0x006e5cc4`）；
5. **位于可执行 `LOAD` 段范围内**：属于 `LOAD[vaddr 0x01f10000..0x01f30000, file_off 0x01988000..0x019a8000, RX]`（权限 `RX`）。

## 7. 回退方法与单补丁还原校验
- 回退脚本：`so_patch/revert_03.py`
- 执行命令：`python3 so_patch/revert_03.py build/ag08_so/single_03/libeuropean-war-6w.so /tmp/reverted_03.so`
- 校验结果：单补丁③ `.so` MD5 = `f7c98fc1ba42b0b96949ad5ed74e70d2`；执行 `revert_03.py` 还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`，与基线 `4e44472909398fe43dc3e78858adcd5a` 一致（见 `reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:5`）。补丁回退或将 `facing.arrow` / `facing.rear_highlight` 设为 `false` 后，Lua 朝向与背击伤害计算照常运行，仅不绘制地图层箭头与高亮。

## 8. 离线验证日志与真机边界说明
- **Unicorn 与 Lua 5.3 验证脚本**：`tools/unicorn_ag08_patch03_overlay.py`、`tools/unicorn_ag09_n1_5_overlay_nonempty.py`、`src/lua/ananke88_facing_overlay.lua`
- **验证日志与离线合成图**：
  - `reports/offline/AG08_Patch03_unicorn_verify.log`：空缓冲区/未初始化/双开关关闭 `1,100` 例原版 vs 补丁③逐返回值与全内存写入零差异；`dir = 0..5` 全部 6 个朝向发出的绘制调用序列与 Lua `rear_cells(dir)` 输出逐格一致；单开关独立控制与越界/无效格跳过核验通过；
  - `reports/offline/AG09_N1_5_nonempty_1000_unicorn.log`：真实 `/usr/bin/lua5.3` 运行 `src/lua/ananke88_facing_overlay.lua` 经 `gb 0x00109a10` 写入 `'FACE'` 缓冲区联调通过；**`1,200` 例非空帧（累计 `7,726` 次覆层绘制，真实执行未打桩 `ecSprite::SetZ` 与 `ecSprite::SetColor`）接下一帧原版 `CLayerOutline::Render`（累计 `21,086` 次 `RenderTri`）逐顶点 `(Z, color, X, Y, U, V)` 对比不一致数 = `0`**；
  - `reports/offline/AG08_N6_5_facing_dir_0.png` .. `AG08_N6_5_facing_dir_5.png`（6 张以原版 `boundary_inner.png` 为占位的战场坐标离线合成图，非游戏截图）。
- **离线模拟边界**：真机 GL 镜头缩放滚动下的视觉遮挡层次与 4 个开关组合测试包切换效果在 Unicorn 中**不能**模拟，已写入 `reports/AG09_N1_7_全解锁测试存档说明.md:109-131` 第 5 项由 Lucian 在手机上实测。

## 9. 与其他补丁的相互影响
- 补丁③改动 `0x001b9694` 与代码洞 `0x01f18000..0x01f181a4`（读 `.bss` `0x01f32000`），与补丁①、补丁②无任何地址重叠或函数交叉，可独立应用或回退。

<!-- ANANKE88 SO-PATCH 03 END -->
