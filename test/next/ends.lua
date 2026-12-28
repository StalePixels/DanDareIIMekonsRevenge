-- Brings a game to one of its ends and saves pictures. scene=level, won, late, record, over.
-- every: seconds between pictures.
local began, playing, frame, started, next_at, n = nil, false, 0, nil, 0, 0
local every = tonumber(opt.every or "2")
local what = opt.scene or "level"
local function game(at, v) poke("game", at, v) end
local function set()
  if what == "over" then game(3, 1) game(25, 255) poke("game", 25, 100) return end
  for i = 14, 18 do game(i, 0x30) end           -- no time left
  game(15, 0x31) game(20, 255) game(21, 1)
  game(22, what == "late" and 3 or 0)
  if what == "record" then for i = 6, 13 do game(i, 0x37) end game(22, 3) end
  if what == "won" then game(2, 3) end
end
tap = mem:install_read_tap(sym["rules"], sym["rules"], "rules", function()
  local sp = cpu.state["SP"].value
  local call = mem:read_u8(sp + 2)
  if call == 33 and not started then            -- into the first room: the last one of its level
    if what == "won" then game(1, 0xAD) poke("souls", 0, 0xAD) game(23, 0xAD) game(26, 255) game(28, 0)
    elseif what == "level" then game(1, 0xEE) poke("souls", 0, 0xEE) end
    if what ~= "over" then game(4, 20) end
  end
  if call == 1 and not playing then playing = true started = machine.time:as_double() + 1.5 end
  if call > 1 and started then if call ~= 6 and call ~= 2 then say("%.2f call %d n %x", machine.time:as_double(), call, mem:read_u8(sp + 3) | mem:read_u8(sp + 4) << 8) end end
  if call == 1 and started and started > 0 and machine.time:as_double() > started and peek("step") == 0 then set() started = 0 next_at = machine.time:as_double() + 0.3 end
end)
watch = emu.add_machine_frame_notifier(function()
  frame = frame + 1
  local t = machine.time:as_double()
  if t < 15 then return end
  if not playing then
    if not began then began = frame end
    local k = (frame - began) % 60
    if k == 1 then key("S", true) elseif k == 8 then key("S", false) end
    if k == 30 then key(opt.who or "1", true) elseif k == 37 then key(opt.who or "1", false) end
    return
  end
  if started == 0 and t >= next_at then
    n = n + 1
    machine.video:snapshot()
    next_at = t + every
  end
end)
