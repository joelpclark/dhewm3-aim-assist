# Building and testing

You need CMake, a C++ compiler and Python 3. The result is in `dist/`: a zip, and the same files unpacked in `dist/package/`.

**Windows**, 32-bit to match dhewm3's official release:

```
cmake -S . -B build -A Win32
cmake --build build --config Release
python scripts/package.py dev build/Release/aimassist.dll
```

**Linux:**

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
python3 scripts/package.py dev build/aimassist.so
```

## Test

Add `-DAA_TESTS=ON` to the first command, build, and run:

```
ctest --test-dir build -C Release --output-on-failure
```

It compares the mod's Xbox formulas with results from the original game's code, which are in
[test/xbox_reference.csv](../test/xbox_reference.csv). GitHub runs it for every pull request.

## Release

Pushing a tag like `v1.0` builds the Windows and Linux libraries, and creates a draft release with the zip.

## Where things are

- `game/AimAssist.cpp`: finds the target and applies both styles
- `game/AimAssistMath.h`: the Xbox formulas
- `game/AimAssistLog.cpp`: the session log
- `mod/`: the settings file and the entry in the *Mods* menu

The rest of `game/` is the [dhewm3 mod SDK](https://github.com/dhewm/dhewm3-sdk) with small changes to call the code above.

A mod replaces all of dhewm3's own game code, so it only has the fixes that are in the SDK. Two were missing and were added here: the
round crosshair on wide screens, and the setting `g_hitEffect`. When dhewm3 gets a new version, compare its `neo/game` with `game/`.
