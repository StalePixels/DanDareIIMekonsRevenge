-- Runs the original in a +3 in MAME from the bytes of the disk, with keys at
-- random, and logs the time and the state of each pass of its main loop.
-- test/rules/time.py starts it.
local env = os.getenv
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(env("DD_LOG"), "w"))
local bytes = assert(io.open(env("DD_MEM"), "rb")):read("*a")
math.randomseed(tonumber(env("DD_SEED") or "1"))
local WHO = tonumber(env("DD_WHO") or "1")
local frame, went, held = 0, false, {}

local function key(line, mask, down)
    for _, f in pairs(m.ioport.ports[":LINE" .. line].fields) do
        if f.mask == mask then if down then f:set_value(1) else f:clear_value() end end
    end
end
local function start()
    ports:write_u8(0x1FFD, 4) ports:write_u8(0x7FFD, 0x33)
    for a = 0x6400, 0xFFFF do mem:write_u8(a, bytes:byte(a + 1)) end
    cpu.state["IFF1"].value = 0 cpu.state["SP"].value = 0x6000 cpu.state["PC"].value = 0xCA40
end
-- Up, down, left, right and fire: 9, 8, 6, 7 and 0, the controls at the start.
local keys = { { 4, 2 }, { 4, 4 }, { 4, 16 }, { 4, 8 }, { 4, 1 } }
local dir = 0
local t0
local function now() return m.time:as_double() end
taps = {
    mem:install_read_tap(0xCD57, 0xCD57, "pass", function()
        if not went then return end
        out:write(string.format("%.6f %02x %d %d\n", now(), mem:read_u8(0xF786), mem:read_u8(0x6100), mem:read_u8(0x6101)))
    end),
    mem:install_read_tap(0xCCE8, 0xCCE8, "room", function() if frame < 100 then return end went = true out:write("room\n") end),
}
note = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if frame == 100 then start() return end
    if frame < 100 then return end
    if not went then
        local n = frame % 40
        key(1, 2, n < 5)                                    -- S
        key(3, WHO, n >= 20 and n < 25)                     -- 1 or 2
        return
    end
    if frame % 12 == 0 then
        if math.random() < 0.06 then dir = 1 - dir end
        for i, k in ipairs(keys) do
            local p = ({ 0.5, 0.2, dir == 0 and 0.85 or 0.05, dir == 1 and 0.85 or 0.05, 0.3 })[i]
            key(k[1], k[2], math.random() < p)
        end
    end
end)
