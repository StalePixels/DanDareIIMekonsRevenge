-- Goes from room to room and saves a picture of each. rooms: hexadecimal numbers with _
-- between. x, y: where he comes in. wait: seconds in each. poke: name.offset.value with _ between, once.
local rooms, n = {}, 0
for r in (opt.rooms or "f3"):gmatch("%x+") do rooms[#rooms + 1] = tonumber(r, 16) end
local began, playing, frame, next_at = nil, false, 0, 0
local wait = tonumber(opt.wait or "2")
local held
local more, again = tonumber(opt.more or "99"), 1e9
tap = mem:install_read_tap(sym["rules"], sym["rules"], "rules", function()
  local sp = cpu.state["SP"].value
  local what = mem:read_u8(sp + 2)
  if what == 1 and not playing then
    playing = true next_at = machine.time:as_double() + 0.3
    for name, at, v in (opt.poke or ""):gmatch("(%a[%w]*)%.(%d+)%.(%d+)") do poke(name, tonumber(at), tonumber(v)) say("%s+%s = %s", name, at, v) end
  end
  if what == 33 and held then           -- into a room: this one
    poke("game", 1, held) poke("souls", 0, held)
    poke("game", 4, tonumber(opt.x or "14")) poke("game", 5, tonumber(opt.y or "40"))
    held = nil
  end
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
  if opt.fire then key("0", frame % 20 < 10) end
  if t >= again then machine.video:snapshot() again = t + more end
  if t >= next_at then
    if n > 0 then machine.video:snapshot() say("room %02x: x %d y %d, %d here", peek("game", 1), peek("bodies"), peek("bodies", 1), peek("n_here")) end
    n = n + 1
    held = rooms[n]
    next_at = t + wait
    again = t + more
    if held then                        -- he walks out to the right, and comes in there
      poke("bodies", 0, 29) poke("bodies", 12, 31) poke("bodies", 13, 10)
    end
  end
end)
