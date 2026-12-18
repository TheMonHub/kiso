kiso.callbacks = {}
kiso.callbacks.onExit = {}
kiso.callbacks.preUpdate = {}
kiso.callbacks.update = {}
kiso.callbacks.postUpdate = {}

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

package.path = ""
package.cpath = ""

kiso.path = table.concat({
  "code/?",
  "code/?/init",
  "lib/share/lua/5.1/?.lua",
  "lib/share/lua/5.1/?/init.lua"
}, ";")

local extensions = ({
    Windows = { "dll" },
    Linux = { "so" },
    OSX = { "so", "dylib" },
})[jit.os] or "so"

kiso.cpath = ""

for _, v in ipairs(extensions) do
    kiso.cpath = kiso.cpath .. ";lib/lib/lua/5.1/?." .. v
end

function kiso.searchKaf(name, path_templates)
  local err = ""
  local modpath = string.gsub(name, "%.", "/")
  for template in string.gmatch(path_templates, "[^;]+") do
    local filepath = string.gsub(template, "%?", modpath)
    local buf = kiso.readKaf(filepath)
    if buf ~= nil then
      return buf, filepath
    end
    err = err .. "\n\tno file '" .. filepath .. "' in KAF"
  end
  return nil, err
end

local function kafLuaLoader(name)
  local buf, filepath = kiso.searchKaf(name, kiso.path)
  if not buf then
    return filepath
  end
  local chunk, err = loadstring(buf, "@" .. filepath)
  if not chunk then
    error("error loading module '" .. name .. "' from KAF '" .. filepath .. "':\n\t" .. err, 2)
  end
  return chunk, filepath
end

local function kafNativeLoader(name)
    local pathExist, path = kiso.searchKaf(name, kiso.cpath)
    if not pathExist then
        return path
    end

    local realPath = kiso.getLibRealPath(path)
    if not realPath then
        return "\n\tunable to extract native library '" .. path .. "'"
    end

    local loader, loadErr = package.loadlib(
        realPath,
        "luaopen_" .. name:gsub("%.", "_")
    )

    if not loader then
        return "\n\tunable to load '" .. path .. "': " .. tostring(loadErr)
    end

    return loader, realPath
end

table.insert(package.loaders, 2, kafNativeLoader)
table.insert(package.loaders, 2, kafLuaLoader)
