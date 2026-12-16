Using Git
=========

When using Git with a KISO project, it is recommended to add a `.gitignore` file.
Typically, you should exclude `lua_modules` directory as you can add them with
pack hook to ensure the native library are the one for the current OS, CPU
architecture, etc.