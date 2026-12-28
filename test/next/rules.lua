-- Logs the state of the rules before each pass, while somebody plays with keys at random
-- and jumps from room to room. test/next/play.py compares it with the same rules on a computer.
local log = assert(io.open(out .. "rules.log", "wb"))
local names = { "game", "bodies", "shots", "souls", "windows", "live", "n_here", "rooms_at", "last_right", "idle", "jump_wait", "roam", "movers",
  "n_movers", "beat", "in_menu", "doors", "turrets", "crusher", "magnet", "magnet2", "magnet_kind", "drops", "n_drops", "drop_at", "blasts", "n_blasts" }
local sizes = {}
for n, s in opt.sizes:gmatch("(%w+)_(%d+)") do sizes[#sizes + 1] = tonumber(s) end
math.randomseed(tonumber(opt.seed or "1"))
local began, playing, frame, count, last, dir = nil, false, 0, 0, -1, 1
local late, most, t0 = 0, tonumber(opt.passes or "500"), 0
local keys = { "9", "8", "6", "7", "0" }
local function word(a) return mem:read_u8(a) | mem:read_u8(a + 1) << 8 end
-- rules(what, n): the arguments are above the return address
tap = mem:install_read_tap(sym["rules"], sym["rules"], "rules", function()
  local sp = cpu.state["SP"].value
  if mem:read_u8(sp + 2) ~= 1 or peek("step") ~= 0 then return end
  if not playing then playing = true t0 = machine.time:as_double() say("game at %.1f", t0) end
  if count >= most then return end
  local room = peek("game", 1)
  log:write(room ~= last and "R" or "P", string.char(mem:read_u8(sp + 3)))
  if room ~= last then log:write(mem:read_range(0x0000, 0x33FF, 8)) end
  last = room
  log:write(mem:read_range(0x3400, 0x3BFF, 8), mem:read_range(0x6640, 0x7F47, 8))
  for i, n in ipairs(names) do local a = sym[n] & 0xFFFF log:write(mem:read_range(a, a + sizes[i] - 1, 8)) end
  count = count + 1
  if count == most then log:close() say("%d passes in %.2f s", count, machine.time:as_double() - t0) end
end)
watch = emu.add_machine_frame_notifier(function()
  frame = frame + 1
  if machine.time:as_double() < 15 then return end
  if not playing then
    if not began then began = frame end
    local k = (frame - began) % 60
    if k == 1 then key("S", true) elseif k == 8 then key("S", false) end
    if k == 30 then key(opt.who or "1", true) elseif k == 37 then key(opt.who or "1", false) end
    return
  end
  if frame % 9 ~= 0 then return end
  if math.random() < 0.05 then dir = 1 - dir end
  for i, k in ipairs(keys) do key(k, math.random() < ({ 0.5, 0.15, dir == 0 and 0.9 or 0.05, dir == 1 and 0.9 or 0.05, 0.35 })[i]) end
end)
