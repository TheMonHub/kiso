Termux compatibility
--------------------

Since this project compiles external libraries from source instead of Termuxs package manager `pkg` and their provided packages.

Compilation could fail for CMake without global variable defined, which is TERMUX.
So, add `-DTERMUX=ON` to the `cmake --build build` so it could compiles.

Beware that the external libraries that wasn't patched for Termux environment could fail during runtime.
