-- Times the ends of the original: jumps to a scene and logs when it reaches each part.
local env = os.getenv
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local bytes = assert(io.open(env("DD_MEM"), "rb")):read("*a")
local out = assert(io.open(env("DD_LOG"), "w"))
local scene, marks = tonumber(env("DD_SCENE"), 16), {}
local frame, went, last = 0, false, 0
local function now() return m.time:as_double() end
taps = {}
for a in env("DD_MARKS"):gmatch("%x+") do
    local p = tonumber(a, 16)
    taps[#taps + 1] = mem:install_read_tap(p, p, "m" .. a, function()
        if went then out:write(string.format("%s %.2f\n", a, (now() - last) * 50.02)) out:flush() last = now() end
    end)
end
note = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if frame == 100 then
        ports:write_u8(0x1FFD, 4) ports:write_u8(0x7FFD, 0x33)
        for a = 0x6400, 0xFFFF do mem:write_u8(a, bytes:byte(a + 1)) end
        cpu.state["IFF1"].value = 0 cpu.state["SP"].value = 0x6000 cpu.state["PC"].value = 0xCA40
    end
    for _, f in pairs(m.ioport.ports[":LINE1"].fields) do
        if f.mask == 2 then if frame > 100 and frame < 400 and frame % 40 < 5 then f:set_value(1) else f:clear_value() end end
    end
    for _, f in pairs(m.ioport.ports[":LINE3"].fields) do
        if f.mask == 1 then if frame > 100 and frame < 400 and frame % 40 > 20 and frame % 40 < 25 then f:set_value(1) else f:clear_value() end end
    end
    if frame == 600 then went = true last = now() if scene ~= 0 then cpu.state["PC"].value = scene end end
end)
