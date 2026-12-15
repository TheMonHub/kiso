KISO Runtime
============

How KISO loads, runs, and stops your app.

App Arguments
-------------

Your app gets only the flags or options after the app path—not the
app path itself.

```sh
kiso run ./my-project --verbose
```

App gets: `--verbose`

Search Paths
------------

* `package.cpath`: Looks for native libraries inside your app's KAF
  file. KISO sets this field to empty.
* `package.path`: Looks for Lua files (`.lua`) and bytecode
  (`.luac`) inside your app's KAF file. KISO sets this field to empty.
* `kiso.path`: Module search paths inside the current KAF (like
  `package.path`, scoped to the KAF).
* `kiso.cpath`: Native library search paths inside the current KAF
  (like `package.cpath`, scoped to the KAF).

Loading Modules
---------------

KISO updates Lua's `require()` to read from your KAF file from the
path set in kiso.path and kiso.cpath. By default, the path are set
to:

* `code/` — Your app's Lua files. File extensions (or anything
  after `.`) are stripped, so `src/main.lua` becomes `code/main`.
* `lib/share/lua/5.1/` — Pure Lua modules.
* `lib/lib/lua/5.1/` — Compiled C modules.

Use dots for folders in `require()`, just like standard Lua.

Example KAF layout:

```text
code/
    main
    foo/
        bar
lib/
    lib/
        lua/
            5.1/
                getch.so
    share/
        lua/
            5.1/
                socket.lua
```

```lua
require("foo.bar")
require("getch")
require("socket")
```

Folder Mapping in KAF
---------------------

Packing a project renames top-level folders inside the KAF file:

| Project Folder | KAF Folder | Example                                |
| -------------- | ---------- | -------------------------------------- |
| `src/`         | `code/`    | `src/main.lua` -> `code/main`          |
| `assets/`      | `data/`    | `assets/image.png` -> `data/image.png` |
| `lua_modules/` | `lib/`     | `lua_modules/...` -> `lib/...`         |

At runtime, use the KAF folder paths, not the original project
folder names.

Startup
-------

1. Load data, modules, and libraries from the KAF file.
2. Run `kiso_boot` to set up the default environment.
3. Run the app's entry point.
4. Start the main loop.

Main Loop
---------

1. Check for registered callbacks.
2. Run registered callbacks (`exit` runs first).
3. Run the `update` callback if not exiting.
4. Sleep if a rate limit is set.
5. Repeat steps 1–4 until exit.

Stopping
--------

When the app exits, KISO runs the `exit` callback first, then frees
resources.
