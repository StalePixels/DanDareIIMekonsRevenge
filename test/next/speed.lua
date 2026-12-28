-- Measures the steps: lines of the screen that the rules and the picture take, and steps that come late.
-- hz=60 sets the Next to 60 Hz before the program starts.
local began, playing, frame, dir = nil, false, 0, 1
local t, sum, most, count, late = {}, {}, {}, {}, 0
local function now() return machine.time:as_double() end
local name = { [1] = "rules", [3] = "view" }
local function word(a) return mem:read_u8(a) | mem:read_u8(a + 1) << 8 end
local open
local function enter(which)
  return function()
    local sp = cpu.state["SP"].value
    local what, back = mem:read_u8(sp + 2), word(sp)
    if which == "rules" and what ~= 1 or which == "view" and what ~= 3 then return end
    if which == "rules" and what == 1 then
      playing = true
      if peek("steps_due") > 0 then late = late + 1 end
    end
    local kind = which .. (which == "rules" and peek("step") or mem:read_u8(sp + 3))
    open = { kind, now(), back }
    if taps[back] == nil then
      taps[back] = mem:install_read_tap(back, back, "back" .. back, function()
        if open and open[3] == back then
          local d = (now() - open[2]) * 50 * 312
          sum[open[1]] = (sum[open[1]] or 0) + d count[open[1]] = (count[open[1]] or 0) + 1
          if d > (most[open[1]] or 0) then most[open[1]] = d end
          open = nil
        end
      end)
    end
  end
end
taps = {}
taps.r = mem:install_read_tap(sym["rules"], sym["rules"], "r", enter("rules"))
taps.v = mem:install_read_tap(sym["view"], sym["view"], "v", enter("view"))
local first
watch = emu.add_machine_frame_notifier(function()
  frame = frame + 1
  if opt.hz and not first and now() > 9 then
    first = true
    local v = nextreg(5) iosp:write_u8(0x243B, 5) iosp:write_u8(0x253B, v | 4)
    say("register 5: %02x", nextreg(5))
  end
  if now() < 15 then return end
  if not playing then
    if not began then began = frame end
    local k = (frame - began) % 60
    if k == 1 then key("S", true) elseif k == 8 then key("S", false) end
    if k == 30 then key(opt.who or "1", true) elseif k == 37 then key(opt.who or "1", false) end
    return
  end
  if frame % 9 == 0 then
    if math.random() < 0.05 then dir = 1 - dir end
    for i, k in ipairs({ "9", "8", "6", "7", "0" }) do key(k, math.random() < ({ 0.5, 0.1, dir == 0 and 0.9 or 0.05, dir == 1 and 0.9 or 0.05, 0.7 })[i]) end
  end
  if frame % 500 == 0 then
    local s = ""
    for k, v in pairs(sum) do s = s .. string.format(" %s %.0f/%.0f", k, v / count[k], most[k]) end
    say("%.1f s, frame %d, room %02x: late %d of %d; lines mean/most:%s", now(), frame, peek("game", 1), late, count["rules0"] and count["rules0"] * 3 or 0, s)
  end
end)
