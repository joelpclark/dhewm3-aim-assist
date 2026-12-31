# Aim assist of the original Xbox version

How the aim assist in the 2005 Xbox version of Doom 3 (by Vicarious Visions) works, and how `aa_mode 2` differs from it.

**In short:**

- While you aim at an enemy, looking around slows down, to about a third if you aim right at its middle.
- While you also fire, the view turns towards the enemy's chest, or a similar point. It turns faster while you strafe.
- Pushing the look stick most of the way, sprinting or an empty clip ends the lock.
- The upper half of a zsec soldier's head gets no assist. On the lower half, the lock pulls the view down to the chest.
- Shots aren't bent. They go where the view points, plus the normal spread.

**How this was found:** by decompiling the game with Ghidra and reading its machine code. Two marks show what was also checked:

- *run*: that part of the original code was executed in an emulator, and gave the same results as the formula. The results are in
  [test/xbox_reference.csv](../test/xbox_reference.csv), and GitHub compares the mod's code with them for every change.
- *measured*: it was checked in the complete game, running in xemu.

## Target

- A line is traced 800 units from the eyes along the view, ignoring weapon kick and view bobbing. It has to hit a living monster of another team.
- What counts as the monster is the box it uses for moving, for example 40x40 units and 72 high for a zsec soldier. **Everything
  outside of the box doesn't count**, like the upper half of a soldier's head. The PC version tests shots against the visible shape
  instead. (*measured*)
- Only the cyberdemon has no such box. The game uses one around its visible shape instead.
- The assist then uses a point on the monster's body: its `aim_joint` (only the arch-vile and the chaingun commando have one),
  or else the first of the joints Chest, Hips, Body and Head it has, or else its origin.
- `r` is the distance between that point and the crosshair, in pixels of the 640x480 screen. It's measured on the last drawn
  screen, so it does include weapon kick and view bobbing, and is one step (1/30 second) old. (*measured*)
- That screen goes from 0 to 639 and from 0 to 479, but the crosshair counts as being at 320, 240. So every point is about half a
  pixel further to the left and down than it should be, and `r` is about 0.7 when aiming exactly at it. (*measured*)
- If the line hits nothing at all within 800 units, not even a wall, the last slowdown and lock stay on. Hitting anything else ends them.

The rules above were *run* with made-up monsters. In the complete game, 244 random directions around a zsec soldier and a fat zombie
all hit or missed as the boxes say. The slowdown fit too. The lock radius was right in all but one, where `r` was 49.8 and the monster was moving.

## Slowdown

If `r` is at most 100, the look input is multiplied by `0.3 + 0.7 * r / 100`, for both axes. If `r` is exactly 0, it's
multiplied by 0, so the look input stops for a step. Because of the half pixel, that hardly ever happens. (*run*, *measured*)

The game also has a setting of 0.6 for the vertical axis, but a bug keeps it from being used.

## Hard lock

Active while all of these are true:

- `r` is at most 50
- the attack button is held and the weapon's clip isn't empty
- the sprint button isn't held
- the look stick is less than about 75% tilted, on each axis

The game runs at 30 steps per second. In every step, the view turns 1 degree towards the target, or exactly to it if it's closer
than that. It turns 4 degrees if it was already locked in the previous step, the look stick isn't touched and the player is
strafing. (*run*, *measured*)

Which way it turns depends on the side of the screen the target is on, and weapon kick moves the screen. If you aim more than 1 degree
too low, the kick of a shot can put the target below the crosshair, and the view then turns further down until the kick fades. (*run*, *measured*)
The shotgun kicks the most, about 10 degrees going by the PC version's files.

Vertical look input is added on top of that. Horizontal look input has no effect once the view is on the target. (*run*, *measured*)

For the measurement, about two minutes of play were recorded. 1202 steps could be compared, 442 of them locked. The mod's formulas
gave the same view angles in all of them, within 0.00002 degrees.

## Differences in this mod

You may notice:

- **Turning speed.** With the stick fully tilted, the Xbox version turns slower: about 170 degrees per second horizontally and 127
  vertically, while dhewm3 has 240 and 130. The stick's response curve is dhewm3's too. The mod doesn't change either, because that would
  affect the whole game.
- **One zombie.** The boxes come from the PC version's files. Of the 68 monsters, one has a different size on the Xbox:
  `monster_zombie_jumpsuit` is 48x48x68 there and 40x40x72 here.
- **Low frame rates.** The original gets weaker if the frame rate drops, because it doesn't account for the length of a step.
  The mod keeps the same turning speed.

Technical:

- dhewm3 runs 60 steps per second instead of 30, so each one turns half as far.
- The 75% limit of the stick is calculated from the `joy_*` settings, because dhewm3 applies those before the mod sees the input.
- dhewm3 multiplies the stick with the real time since the previous step. Below 60 fps it runs several steps in one frame, and the
  first one gets nearly all of the movement. So the mod goes by the speed of the stick over at least 8 ms to tell if it's
  untouched or past the limit.
- With dhewm3's option to always run (`in_alwaysRun`), the run button doesn't stop the lock. The Xbox version has no such option.
