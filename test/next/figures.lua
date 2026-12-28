-- Saves the pages of the figures, 59 to 73, from the RAM when the menu is there.
local done
watch = emu.add_machine_frame_notifier(function()
  if done or machine.time:as_double() < tonumber(opt.at or "17") then return end
  done = true
  local f = assert(io.open(out .. "figures.bin", "wb"))
  f:write(pinesy.ram_read(0x40000 + 59 * 0x2000, 15 * 0x2000)) f:close() say("saved")
end)
