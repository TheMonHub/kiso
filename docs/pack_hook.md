Pack Hook
=========

Inside your project root directory, you can create a file called `hook.lua`.
KISO will run this Lua file everytime the project is being packed into KAF.
This includes when running the project from directory as it packs into KAF
internally.

`projectRootDir` is a global variable containing a path to project root.
It is defined when running `hook.lua` and you may choose to do whatever
with it.

If `hook.lua` errors in any way the packing project will be canceled.