# Controller Aim Assist for dhewm3

Adds controller aim assist to the original Doom 3 (2004), running on [dhewm3](https://dhewm3.org). Choose between the style of
**Doom 3 BFG Edition** and that of the **original Xbox version**.

> **AI disclosure:** this mod was built with AI. [Read how it was used](#ai-use).

## What you get

- **BFG Edition style** (default). Looking around slows down near an enemy, and the view is pulled slightly towards it while you move.
- **Original Xbox style.** Looking around slows down while you aim at an enemy, and the view locks on to it while you fire. It follows
  the original's formulas, which were worked out from the game itself. [How it works](docs/XBOX.md)
- **Switch while playing**, or turn off the parts you don't like.

It doesn't change any of Doom 3's or dhewm3's files, and by default it doesn't assist the mouse.

## What you need

- Doom 3 with dhewm3 1.5.5, on Windows (32-bit version) or Linux (64-bit version)
- A controller

The mod is for **single player**. Resurrection of Evil isn't supported yet.

It has been played on Windows with an Xbox controller, and on a Steam Machine with a Steam Controller.

## Install

1. Close the game.
2. Download the zip from the newest [release](https://github.com/joelpclark/dhewm3-aim-assist/releases).
3. Unpack it into the folder that has `dhewm3.exe` (Windows) or `dhewm3` (Linux). `aimassist.dll` and `aimassist.so` have to be next to
   that file, not inside the `aimassist` folder. If you're updating, keep a copy of `aimassist/aimassist.cfg` if you changed it.
4. Start the game and pick *Controller Aim Assist* in the *Mods* menu. dhewm3 doesn't remember this. To always start with the mod, add
   `+set fs_game aimassist` to the command that starts dhewm3.
5. Set up your controller, as shown below.

**Your saves:** dhewm3 keeps them separately for each mod. To continue a game, copy it from `base/savegames` to `aimassist/savegames`, in
[dhewm3's folder for saves](#something-not-working). This also works in the other direction.

**Flatpak,** or if you can't write to dhewm3's folder: unpack the zip somewhere dhewm3 can read, move the `aimassist` folder next to `base` in
your Doom 3 folder, and start dhewm3 with `+set fs_gameDllPath /that/folder +set fs_game aimassist`. This hasn't been tried with the Flatpak yet.

## Set up your controller

dhewm3 has no controller buttons set up at first. If yours do nothing while you play, open the console with **Shift+Esc** while the mod is
running, and enter:

```
exec gamepad.cfg
```

This loads dhewm3's own layout, and you only need to do it once. To change buttons, stick speed or inverted look, press **F10**.

**Steam Input,** also on the Steam Machine and Steam Deck: choose a **Gamepad** template for the game, so the sticks don't act as a mouse or
keyboard. You can put **F8** on a rear button to switch the aim assist.

## Options

Press **F8** to switch between off, BFG Edition and Xbox. The game remembers your choice.

Everything else is in `aimassist/aimassist.cfg`, with an explanation of each setting. Restart the game after changing it. You can:

- change the strength of the slowdown, pull and lock, or turn off each of them
- put the switch on a controller button
- allow the assist for a mouse, for controllers that act as one (`aa_allowMouse`)

**Stretched health and ammo display?** That's how dhewm3 shows it on wide screens, also without this mod. To fix it, get
`dhewm3-wide-guis` from [dhewm3's 1.5.5 release](https://github.com/dhewm/dhewm3/releases/tag/1.5.5) and put its `zWideGuis_D3.pk4` into the
`base` folder. It works with this mod, but older saves then restart at the beginning of their level.

## Something not working?

Look for a log in `aimassist/logs`, in the folder where dhewm3 keeps your saves:

- Windows: `Documents\My Games\dhewm3`
- Linux: `~/.local/share/dhewm3`, or `~/.var/app/org.dhewm3.Dhewm3/data/dhewm3` with Flatpak

The mod writes one for each session.

- **There's no log:** the mod didn't load. Check where the files are, and that you picked the mod.
- **The controller does nothing in the game,** but works in the menu: load the button layout, as shown above.
- **There's no assist:** press F8 to check that it's on. If the log shows a high mouse percentage, your controller acts as a mouse.

To report a problem, [open an issue](https://github.com/joelpclark/dhewm3-aim-assist/issues) and attach the log. It has your aim assist and
controller settings, level names, and about once a minute the frame rate, the top stick speed and how long the assist was active. It has no
personal names or folder paths. To turn it off, set `aa_log` to 0 in `aimassist.cfg`.

## Uninstall

Delete `aimassist.dll`, `aimassist.so` and the `aimassist` folder next to them. Your saves are in a different folder and stay there.

## More about the mod

- [How the Xbox version's aim assist works](docs/XBOX.md), and where this mod differs
- [Building and testing](docs/building.md)

Not affiliated with id Software, Vicarious Visions or the dhewm3 project. Doom 3 belongs to its owners. No game files are included.

## AI use

AI generated code can be a bit of a hot button issue for some, so I want to be transparent that this project was implemented with heavy AI
usage. All code I added to this project was generated with Claude Code, as well as tooling for research purposes. The original Xbox port was
decompiled with Ghidra and I had Claude help me analyze it so I could make decisions. I am an experienced software engineer that has been in
the field for over a decade, this is just something I do as a hobby in my spare time, so I don't have enough leisure hours to make
meaningful progress otherwise. All code was thoroughly reviewed and tested by me, and I was the ultimate judge on game feel and how it
plays.

## License

GPLv3 with id Software's additional terms, see [COPYING.txt](COPYING.txt). Based on the
[dhewm3 mod SDK](https://github.com/dhewm/dhewm3-sdk), whose own README is in [docs/SDK-README.md](docs/SDK-README.md). The BFG style is
adapted from the [Doom 3 BFG Edition source code](https://github.com/id-Software/DOOM-3-BFG).
