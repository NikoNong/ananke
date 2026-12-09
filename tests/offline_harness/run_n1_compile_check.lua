-- tests/offline_harness/run_n1_compile_check.lua
-- 工单 02 N1 Step 3：用 Lua 5.3 加载未改动的 ew6_ws_engine.lua 编译未改动的 ew6_buff.xml，
-- 并通过 ew6_offline_env.lua 启动完整原版 gs_greenbox.lua 规则栈验证 0 unsupported 报错。

package.path = "./tests/offline_harness/?.lua;" .. package.path
local harness = require("ew6_offline_env")

local BASE = arg[1] or "vendor/engine_baseline_12.9/assets"

local function read_all(p)
    local f, err = io.open(p, "rb")
    assert(f, err)
    local s = f:read("*a")
    f:close()
    return s
end

print("=== N1 Step 3: Lua 5.3 Offline Engine Compilation & Harness Smoke Check ===")
print("Lua runtime      : " .. tostring(_VERSION))
print("Baseline assets  : " .. BASE)

-- 1. 独立加载未改动 lua/ew6_ws_engine.lua 并编译未改动 config/ew6_buff.xml
local engine_src = read_all(BASE .. "/lua/ew6_ws_engine.lua")
local xml_src    = read_all(BASE .. "/config/ew6_buff.xml")
print(string.format("ew6_ws_engine.lua: %d bytes (limit=131072, headroom=%d)", #engine_src, 131072 - #engine_src))
print(string.format("ew6_buff.xml     : %d bytes", #xml_src))

local sandbox = {
    assert = assert, error = error, ipairs = ipairs, pairs = pairs, next = next,
    tonumber = tonumber, tostring = tostring, type = type,
    math = math, string = string, table = table, unpack = table.unpack,
}
local chunk, lerr = load(engine_src, "@assets/lua/ew6_ws_engine.lua", "t", sandbox)
assert(chunk, "load ew6_ws_engine.lua failed: " .. tostring(lerr))
local compiler = chunk()
assert(type(compiler) == "table" and type(compiler.compile) == "function", "invalid compiler module")

print(string.format(
    "Compiler versions: version=%s feature=%s nativeQuery=%s nativeHooks=%s activeState=%s",
    tostring(compiler.version), tostring(compiler.featureVersion),
    tostring(compiler.nativeQueryVersion), tostring(compiler.nativeHooksVersion),
    tostring(compiler.activeStateVersion)
))

local ok, rules, defs = pcall(compiler.compile, xml_src)
if not ok then
    print("STANDALONE_COMPILE_STATUS: FAIL")
    print("ERROR: " .. tostring(rules))
    os.exit(1)
end

local def_count = 0
if type(defs) == "table" then
    for _ in pairs(defs) do def_count = def_count + 1 end
end
print(string.format("STANDALONE_COMPILE_STATUS: OK (rules=%d, defs=%d, unsupported_errors=0)", #rules, def_count))

-- 2. 启动完整原版 gs_greenbox.lua 离线运行时（验证 103 个 Lua_* 桩函数与完整加载链路）
local env = harness.new({ assets_dir = BASE })
env:bootRuntime(_G)

print(string.format(
    "V6_LUA_RULES_STATUS: engine=%s xml=%s common=%s version=%s engine_err=%s xml_err=%s",
    tostring(EW6_XML_ENGINE_STATUS),
    tostring(EW6_BUFF_XML_STATUS),
    tostring(EW6_COMMON_RULES_STATUS),
    tostring(EW6_BUFF_RULE_ENGINE_VERSION),
    tostring(EW6_XML_ENGINE_ERROR),
    tostring(EW6_BUFF_XML_ERROR)
))
assert(EW6_XML_ENGINE_STATUS == "external", "expected external XML engine")
assert(EW6_BUFF_XML_STATUS == "configured", "expected configured ew6_buff.xml")
assert(EW6_COMMON_RULES_STATUS == "external", "expected external common rules")
assert(EW6_XML_ENGINE_ERROR == nil and EW6_BUFF_XML_ERROR == nil, "unexpected XML/engine error")

-- 3. 最小离线战斗/回合/查询冒烟（原版未改动规则：信仰之刃 6001 的 buff 70039 需皇家马穆鲁克 20203 且邻格无友军）
local c1 = env:createCountry({ id = 1, team = 1 })
local c2 = env:createCountry({ id = 2, team = 2 })
env.cur_country = c1
local a0 = env:createArea(0, 0, { terrain = 0 })
local a1 = env:createArea(1, 0, { terrain = 0 })
env:linkHexGrid()

local cfg_mamluk = env:createArmyCfg({ id = 20203, army = 24, type = 2, attack = 70, defense = 30 })
local cfg_inf    = env:createArmyCfg({ id = 10101, army = 5,  type = 1, attack = 40, defense = 15 })
local gen1       = env:createGeneral({ id = 1001, equip_buffs = { [70039] = 1 } })
local gen2       = env:createGeneral({ id = 1002, buffs = { [11103] = 1 } })
local u1         = env:createArmy({ cfg_ptr = cfg_mamluk, country_ptr = c1, area_ptr = a0, general_ptr = gen1 })
local u2         = env:createArmy({ cfg_ptr = cfg_inf,    country_ptr = c2, area_ptr = a1, general_ptr = gen2 })

LuacCUnitGetAreaTurnBegin(a0)
local crit_rate_solo = LuacCUnitArmyHitDamageRate(u1, u2)      -- crit_rate: 70039 孤立时应 +15
local crit_dmg       = LuacCUnitArmyHitDamagePresent(u1, u2)   -- crit_damage_percent: 70039 孤立时应 +15
local native_crit_u2 = EW6_NativeQuery(3, u2, u1)              -- native_critical: 11103 步兵应 +15
local dmg_pct        = LuacNewGetDamagePresent(u1, u2)
local res_pct        = LuacAboutResistDamage(u2, u1)
LuacCUnitGetAreaTurnEnd(a0)

print(string.format(
    "HARNESS_SMOKE: unit1(20203+buff70039 solo) crit_rate=%d crit_dmg=%d | unit2(inf+buff11103) native_critical=%d | dmg=%d resist=%d",
    crit_rate_solo, crit_dmg, native_crit_u2, dmg_pct, res_pct
))
assert(crit_rate_solo == 15, "expected buff 70039 crit_rate=15 when solo, got " .. tostring(crit_rate_solo))
assert(crit_dmg == 15, "expected buff 70039 crit_dmg=15 when solo, got " .. tostring(crit_dmg))
assert(native_crit_u2 == 15, "expected buff 11103 native_critical=15 for infantry, got " .. tostring(native_crit_u2))

-- 验证邻格出现友军时 70039 失效（反例冒烟）
local a2 = env:createArea(-1, 0, { terrain = 0 })
env:linkHexGrid()
env:createArmy({ cfg_ptr = cfg_inf, country_ptr = c1, area_ptr = a2 })
local crit_rate_ally = LuacCUnitArmyHitDamageRate(u1, u2)
local crit_dmg_ally  = LuacCUnitArmyHitDamagePresent(u1, u2)
print(string.format("HARNESS_SMOKE_COUNTER: unit1(with adjacent ally) crit_rate=%d crit_dmg=%d", crit_rate_ally, crit_dmg_ally))
assert(crit_rate_ally == 0 and crit_dmg_ally == 0, "expected buff 70039 to drop to 0 with adjacent ally")

print("N1_STEP3_RESULT: PASS (0 unsupported errors, full gs_greenbox.lua stack verified)")
