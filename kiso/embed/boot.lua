kiso.callbacks = {}
kiso.callbacks.onExit = {}
kiso.callbacks.update = {}

kiso.enum = {}

local ext = package.cpath:match("%?%.(%w+)") or "so"
local sep = package.config:sub(1, 1)
local base = kiso.externPath:match("[/\\]$") and kiso.externPath or (kiso.externPath .. sep)

package.cpath = package.cpath:gsub(";.*", "") .. ";" .. base .. "?." .. ext
package.path = "./?.lua;./?.luac"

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