# Mini Exchange

A small electronic exchange written in C++20. Work in progress.

## Build and test

Requires CMake 3.25 or newer and a C++20 compiler.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Other presets: `release` (optimised) and `asan` (AddressSanitizer and UndefinedBehaviorSanitizer).
