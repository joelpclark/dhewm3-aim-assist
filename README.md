# Controller Aim Assist for dhewm3

A mod for the original Doom 3 (2004) running on [dhewm3](https://dhewm3.org). It adds two styles of controller aim assist:

- **BFG Edition** (default): looking around slows down near an enemy, and the view is pulled slightly towards it while you move.
- **Original Xbox version**: looking around slows down while you aim at an enemy, and the view locks on to it while you fire.
  Each part can be turned off separately. [How it works](docs/XBOX.md)

It assists only the controller, not the mouse, and only in single player. The savegame format is unchanged, but
dhewm3 keeps the saves of each mod in its own folder, so copy yours from `base/savegames` to `aimassist/savegames` to continue them.
Resurrection of Evil isn't supported yet.

## Installing

You need Doom 3 with dhewm3 1.5.5.

1. Download the zip from the [releases](https://github.com/joelpclark/dhewm3-aim-assist/releases).
2. Unpack it into the folder that has `dhewm3.exe` (Windows) or `dhewm3` (Linux). `aimassist.dll` and `aimassist.so` have to be
   next to it, not inside the `aimassist` folder.
3. Start the game and pick *Controller Aim Assist* in the *Mods* menu, or start dhewm3 with `+set fs_game aimassist`.

If you can't write to dhewm3's folder, for example with Flatpak, unpack the zip somewhere dhewm3 can read, and start it with
`+set fs_gameDllPath /that/folder +set fs_game aimassist`. The `aimassist` folder then goes next to `base` in your Doom 3 folder.

## Settings

Press **F8** to switch between off, BFG Edition and Xbox while playing.

Everything else is in `aimassist/aimassist.cfg`, including how to put the switch on a controller button. Keep a copy of your
changes before updating the mod, because the zip contains this file.

If your controller is set up to act as a mouse, for example in Steam Input, set `aa_allowMouse` to 1 there.

## Something not working?

The mod writes a log of each session to `aimassist/logs`, in the folder where dhewm3 keeps your saves:

- Windows: `Documents\My Games\dhewm3`
- Linux: `~/.local/share/dhewm3`, or `~/.var/app/org.dhewm3.Dhewm3/data/dhewm3` with Flatpak

It has the version, the aim assist and controller settings, level names, and about once a minute the frame rate, the top stick speed
and how long the assist was active. It has no personal names or folder paths. If there's no log after playing, the mod didn't load.
The files are small, and you can delete them any time. To turn the log off, set `aa_log` to 0 in `aimassist.cfg`.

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

The result is in `dist/`. Add `-DAA_TESTS=ON` to the first command to also build the test of the Xbox formulas, and run it with `ctest`.

Pushing a tag like `v1.0` builds both and creates a draft release.

## License

GPLv3 with id Software's additional terms, see [COPYING.txt](COPYING.txt). Based on the
[dhewm3 mod SDK](https://github.com/dhewm/dhewm3-sdk), whose own README is in [docs/SDK-README.md](docs/SDK-README.md).
The BFG style is adapted from the [Doom 3 BFG Edition source code](https://github.com/id-Software/DOOM-3-BFG).
