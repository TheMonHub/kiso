kiso.callbacks = {}
kiso.callbacks.onExit = {}
kiso.callbacks.update = {}

kiso.enum = {}

kiso.enum.exitRequestType = {
    Interrupt = 2,
    Terminate = 15,
}

function kiso.callbacks.onExitRequest()
    kiso.exit(0)
end

function kiso.callbacks.onError(msg)
    local notNilMsg = msg or ""
    print("[ERROR] " .. notNilMsg)
    kiso.exit(1)
end

kiso.path = table.concat({
  "src/?.lua",
  "src/?/init.lua",
  "lib/share/lua/5.1/?.lua",
  "lib/share/lua/5.1/?/init.lua",
}, ";")

local function searchKaf(name, path_templates)
  local err = ""
  local modpath = string.gsub(name, "%.", "/")
  for template in string.gmatch(path_templates, "[^;]+") do
    local filepath = string.gsub(template, "%?", modpath)
    local buf = kiso.readKaf(filepath)
    if buf != nil then
      return buf, filepath
    end
    err = err .. "\n\tno file '" .. filepath .. "' in KAF"
  end
  return nil, err
end

local function kafLuaLoader(name)
  local buf, filepath = searchKaf(name, kiso.path)
  if not buf then
    return filepath
  end
  local chunk, err = loadstring(buf, "@" .. filepath)
  if not chunk then
    error("error loading module '" .. name .. "' from KAF '" .. filepath .. "':\n\t" .. err, 2)
  end
  return chunk, filepath
end

table.insert(package.loaders, 2, kafLuaLoader)
