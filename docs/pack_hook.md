Pack Hook
=========

Inside your project root directory, you can create a file called `hook.lua`.
KISO will run this Lua file everytime the project is being packed into KAF.
This includes when running the project from directory as it packs into KAF
internally.

The current working directory is guaranteed to be the same as project root
directory when executing `hook.lua`.

If `hook.lua` errors in any way the packing project will be canceled.

Example
-------

```lua
-- Create lua_modules folder
local is_windows = package.config:sub(1, 1) == "\\"

local mkdir_cmd
if is_windows then
    mkdir_cmd = 'if not exist "lua_modules\\" mkdir "lua_modules"'
else
    mkdir_cmd = 'mkdir -p "lua_modules"'
end

local res, _, code = os.execute(mkdir_cmd)
local ok = (res == true or res == 0)
if not ok then
    error("Failed to create 'lua_modules' directory (exit code: " .. tostring(code or res) .. ")")
end

-- Install LuaRocks packages
local packages = {
    "luafilesystem",
    "luasocket",
}

for _, pkg in ipairs(packages) do
    local res = os.execute('luarocks install ' .. pkg)
    if res ~= true and res ~= 0 then
        error("Failed to install: " .. pkg)
    end
end
```