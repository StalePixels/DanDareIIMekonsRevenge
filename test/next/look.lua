-- Plays with keys at random and saves pictures. at: seconds of the pictures, with _
-- between. who: 1 Dan, 2 the Mekon. room: go there. still: no keys.
local shots, n = {}, 1
for s in (opt.at or "14_20_30"):gmatch("[%d.]+") do shots[#shots + 1] = tonumber(s) end
local began, playing, frame, seed = nil, false, 0, tonumber(opt.seed or "1")
math.randomseed(seed)
local keys = { "9", "8", "6", "7", "0" }
local dir, moved = 1, false
watch = emu.add_machine_frame_notifier(function()
  frame = frame + 1
  local t = machine.time:as_double()
  while shots[n] and t >= shots[n] do
    machine.video:snapshot()
    say("picture %d at %.1f room %02x x %d y %d step %d", n, t, peek("game", 1), peek("bodies"), peek("bodies", 1), peek("step"))
    n = n + 1
  end
  if t < tonumber(opt.start or "16") then return end
  if peek("game", 1) == 0 or not playing then
    if not began then began = frame end
    local k = (frame - began) % 60
    if k == 1 then key("S", true) elseif k == 8 then key("S", false) end
    if k == 30 then key(opt.who or "1", true) elseif k == 37 then key(opt.who or "1", false) end
    if peek("bodies", 1) ~= 0 and peek("game", 1) ~= 0 then playing = true say("game at %.1f", t) key("S", false) key(opt.who or "1", false) end
    return
  end
  if opt.still or frame % 9 ~= 0 then return end
  if math.random() < 0.05 then dir = 1 - dir end
  for i, k in ipairs(keys) do
    local p = ({ 0.5, 0.15, dir == 0 and 0.9 or 0.05, dir == 1 and 0.9 or 0.05, 0.35 })[i]
    key(k, math.random() < p)
  end
end)
