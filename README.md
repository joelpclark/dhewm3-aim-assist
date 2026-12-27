# Controller Aim Assist for dhewm3

A mod for the original Doom 3 (2004) running on [dhewm3](https://dhewm3.org).

**Work in progress.** This version builds and loads, but does not change the game yet.

## Building

Windows (32-bit, to match dhewm3's official release):

```
cmake -S . -B build -A Win32
cmake --build build --config Release
python scripts/package.py dev build/Release/aimassist.dll
```

Linux:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
python3 scripts/package.py dev build/aimassist.so
```

The result is in `dist/package/`. Copy its contents into the folder that has `dhewm3.exe` and start dhewm3 with `+set fs_game aimassist`.

If you can't write to that folder (Flatpak, for example), leave the library anywhere and add `+set fs_gameDllPath /folder/with/the/library`.

## License

GPLv3 with id Software's additional terms, see [COPYING.txt](COPYING.txt). Based on the
[dhewm3 mod SDK](https://github.com/dhewm/dhewm3-sdk), whose own README is in [docs/SDK-README.md](docs/SDK-README.md).
