KISO
====

KISO is an application framework you can use to make all sorts of software
in lua, from games to tools. KISO is and will always be FOSS.

About
-----

KISO is a framework written in C23, which you can use to create
applications, games, and more. It uses LuaJIT
as its scripting language.

KISO supports running on Windows, Linux, and in the future, MacOS.
Currently, KISO doesn't support macOS. Contributions are welcome.

Building
--------

To build KISO, you will need the following installed in your system:
- CMake (4.4+)
- Make
- Ninja (optional)
- Git
- Clang (C23)
- LLD

The dependencies built from
source right in the repository which then gets statically linked are not listed here.

You can then directly run the build commands through CMake.

```bash
cmake -B build -G Ninja
cmake --build build
sudo cmake --install build # optional! install KISO command-line tools
```

Contributing
------------

Consider contributing to KISO to help it improve for everyone.
Details regarding the contribution guidelines are written in
[CONTRIBUTING.md](CONTRIBUTING.md)

License
-------

KISO is distributed under Apache License, Version 2.0. An open-source,
permissive license. You can get its information at
www.apache.org/licenses/LICENSE-2.0 or in this repository.
