local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local function say(...) print("probe: " .. string.format(...)) end
-- A variable in main memory, by its name in C.
local function peek(name, at) return mem:read_u8((sym[name] & 0xFFFF) + (at or 0)) end
local function peekw(name, at) return peek(name, at) | peek(name, (at or 0) + 1) << 8 end
local function poke(name, at, v) mem:write_u8((sym[name] & 0xFFFF) + at, v) end
-- The keys, by half row from CAPS SHIFT on, and by bit.
local where = { CAPS = { 0, 1 }, A = { 1, 1 }, S = { 1, 2 }, D = { 1, 4 }, Q = { 2, 1 }, ["1"] = { 3, 1 }, ["2"] = { 3, 2 }, ["3"] = { 3, 4 },
  ["4"] = { 3, 8 }, ["0"] = { 4, 1 }, ["9"] = { 4, 2 }, ["8"] = { 4, 4 }, ["7"] = { 4, 8 }, ["6"] = { 4, 16 }, P = { 5, 1 }, O = { 5, 2 },
  I = { 5, 4 }, ENTER = { 6, 1 }, L = { 6, 2 } }
local function key(c, on)
  local w = where[c]
  for _, f in pairs(machine.ioport.ports[":LINE" .. w[1]].fields) do
    if f.mask == w[2] then if on then f:set_value(1) else f:clear_value() end end
  end
end
local iosp = cpu.spaces["io"]
local function nextreg(n)
  local was = iosp:read_u8(0x243B)
  iosp:write_u8(0x243B, n)
  local v = iosp:read_u8(0x253B)
  iosp:write_u8(0x243B, was)
  return v
end
