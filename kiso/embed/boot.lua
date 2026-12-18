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

function kiso.searchKaf(name, path_templates, sep, rep)
    sep = sep or "."
    rep = rep or "/"
    local modpath = name
    if sep ~= "" then
        local escaped_sep = string.gsub(sep, "([%^%$%(%)%%%.%[%]%*%+%-%?])", "%%%1")
        local escaped_rep = string.gsub(rep, "%%", "%%%%")
        modpath = string.gsub(name, escaped_sep, escaped_rep)
    end
    local escaped_modpath = string.gsub(modpath, "%%", "%%%%")
    local err = {}
    for template in string.gmatch(path_templates, "[^;]+") do
        local filepath = string.gsub(template, "%?", escaped_modpath)
        if kiso.kafExists(filepath) then
            return filepath
        end
        err[#err + 1] = "\n\tno file '" .. filepath .. "' in KAF"
    end
    return nil, table.concat(err)
end

local function kafLuaLoader(name)
    local filepath, err = kiso.searchKaf(name, kiso.path)
    if not filepath then
        return err
    end
    local buf = kiso.readKaf(filepath)
    if not buf then
        return "\n\tunable to read '" .. filepath .. "' from KAF"
    end
    local chunk, loadErr = loadstring(buf, "@" .. filepath)
    if not chunk then
        error("error loading module '" .. name .. "' from KAF '" .. filepath .. "':\n\t" .. loadErr, 2)
    end
    return chunk, filepath
end


local function kafNativeLoader(name)
    local filepath, err = kiso.searchKaf(name, kiso.cpath)
    if not filepath then
        return err
    end
    local realPath = kiso.getLibRealPath(filepath)
    if not realPath then
        return "\n\tunable to extract native library '" .. filepath .. "'"
    end
    local symbolName = "luaopen_" .. name:gsub("^.*%-", ""):gsub("%.", "_")
    local loader, loadErr = package.loadlib(realPath, symbolName)
    if not loader then
        return "\n\tunable to load '" .. filepath .. "': " .. tostring(loadErr)
    end
    return loader, realPath
end

table.insert(package.loaders, 2, kafNativeLoader)
table.insert(package.loaders, 2, kafLuaLoader)
