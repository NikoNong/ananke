-- src/lua/ananke88_facing_overlay.lua
-- 工单 05 N6.1-N6.2 / 补充工单 09 N1.5.4：
-- Lua 侧将单位朝向箭头（kind=1）与敌军背后 3 格高亮（kind=2）写入
-- libeuropean-war-6w.so 运行期共享缓冲区 ew_base + 0x01f32000 ('FACE' = 0x46414345)
-- 所用 libgreenbox.so 原生导出接口：
--   1. Lua_LoadELFMemoryBase("libeuropean-war-6w.so") -> gb vaddr 0x00106808 (核心实现 gb 0x001067f0)
--   2. Lua_WritePointerOperation_uint32t(base, byte_offset, u32_val) -> gb vaddr 0x00102aa8 (写指令 gb 0x00109a10)
-- ANANKE88 BEGIN

local DEFAULT_CFG = require("ANANKE88_config")

local M = {}

local MAGIC_FACE_LE = 0x46414345 -- 小端字节序 'E','C','A','F' -> 内存字节 "FACE"
local OVERLAY_RVA   = 0x01F32000 -- libeuropean-war-6w.so .bss 覆层共享区偏移
local CAVE_MAX_CAP  = 508        -- 补丁③ 代码洞单帧钳位上限 (0x1fc = 508 项，占用 16 + 508*8 = 4080 B <= 4096 B)

-- 计算给定朝向 dir (0..5) 的背后 3 个方向：(dir+2)%6, (dir+3)%6, (dir+4)%6
function M.rear_dirs(dir)
    if type(dir) ~= "number" or dir < 0 or dir > 5 then
        return {}
    end
    return { (dir + 2) % 6, (dir + 3) % 6, (dir + 4) % 6 }
end

function M.create_writer(G, cfg)
    G = G or _G
    cfg = cfg or DEFAULT_CFG

    local writer = {
        cfg = cfg,
        G = G,
        cached_buf_base = 0,
    }

    -- 解析 ew_base + 0x01f32000 缓冲区首地址
    function writer.resolve_buffer_base()
        if writer.cached_buf_base ~= 0 then
            return writer.cached_buf_base
        end
        if type(G.Lua_LoadELFMemoryBase) ~= "function" then
            return 0
        end
        local ew_base = G.Lua_LoadELFMemoryBase("libeuropean-war-6w.so") or 0
        if type(ew_base) ~= "number" or ew_base == 0 then
            return 0
        end
        local rva = (cfg.facing and cfg.facing.overlay_buffer_rva) or OVERLAY_RVA
        writer.cached_buf_base = ew_base + rva
        return writer.cached_buf_base
    end

    -- 计算配置开关位掩码 flags：bit 0 = facing.arrow，bit 1 = facing.rear_highlight
    function writer.compute_flags()
        local fcfg = cfg.facing
        if not fcfg or fcfg.enabled == false then
            return 0
        end
        local flags = 0
        if fcfg.arrow ~= false then
            flags = flags | 1
        end
        if fcfg.rear_highlight ~= false then
            flags = flags | 2
        end
        return flags
    end

    -- 向 ew_base + 0x01f32000 写入一帧朝向覆层数据
    -- items: 数组，每项为 { area_id = <uint32>, kind = <1|2>, dir = <0..5> }
    -- 写入顺序：先将 +0x04 (count) 置 0 再写数据项，最后写 +0x00 (magic) 与 +0x04 (count)，避免半帧撕裂
    function writer.flush_items(items)
        local write_u32 = G.Lua_WritePointerOperation_uint32t
        if type(write_u32) ~= "function" then
            return false, "MISSING_WRITE_UINT32"
        end
        local buf_base = writer.resolve_buffer_base()
        if buf_base == 0 then
            return false, "MISSING_EW_BASE"
        end

        local flags = writer.compute_flags()
        local n = 0
        if flags ~= 0 and type(items) == "table" then
            n = math.min(#items, CAVE_MAX_CAP)
        end

        -- 1. 先把 count (+0x04) 清零，渲染侧代码洞在 0x01f18018 处见 count==0 即直通跳过
        write_u32(buf_base, 0x04, 0)
        write_u32(buf_base, 0x08, flags)
        write_u32(buf_base, 0x0C, 0)

        -- 2. 逐条写入 8 字节项：+0x10 + (i-1)*8 = area_id，+0x14 + (i-1)*8 = kind | (dir << 8)
        local written = 0
        for i = 1, n do
            local it = items[i]
            local kind = it and it.kind or 0
            local dir  = it and it.dir or 0
            local aid  = it and it.area_id or 0
            if (kind == 1 or kind == 2) and dir >= 0 and dir <= 5 and aid >= 0 then
                local byte_off = 0x10 + written * 8
                local packed_meta = (kind & 0xFF) | ((dir & 0xFF) << 8)
                write_u32(buf_base, byte_off, aid)
                write_u32(buf_base, byte_off + 4, packed_meta)
                written = written + 1
            end
        end

        -- 3. 写入 'FACE' 魔数 (0x46414345) 并发布最终条数 written
        local magic = (cfg.facing and cfg.facing.overlay_magic_u32) or MAGIC_FACE_LE
        write_u32(buf_base, 0x00, magic)
        write_u32(buf_base, 0x04, written)
        return true, written
    end

    -- 清空覆层缓冲区（退出战场或关闭朝向覆层时调用）
    function writer.clear()
        local write_u32 = G.Lua_WritePointerOperation_uint32t
        local buf_base = writer.resolve_buffer_base()
        if type(write_u32) ~= "function" or buf_base == 0 then
            return false
        end
        write_u32(buf_base, 0x04, 0)
        write_u32(buf_base, 0x08, 0)
        return true
    end

    return writer
end

return M
-- ANANKE88 END
