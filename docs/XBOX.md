# Aim assist of the original Xbox version

How the aim assist in the 2005 Xbox version of Doom 3 (by Vicarious Visions) works, and how `aa_mode 2` differs from it.

This was found by reading the game's machine code. Where it says *run*, that part of the original code was also executed in an
emulator and gave the same results as the formula. [test/xbox_reference.csv](../test/xbox_reference.csv) has those results, and
CI compares the mod's code with them. Nothing was measured in the running Xbox game.

## Target

- A line is traced 800 units from the eyes along the view, ignoring weapon kick and view bobbing. It has to hit a living monster of another team.
- The assist then uses a point on the monster's body: its `aim_joint` (only the arch-vile and the chaingun commando have one),
  or else the first of the joints Chest, Hips, Body and Head it has, or else its origin.
- `r` is the distance between that point and the crosshair, in pixels of the 640x480 screen. This does include
  weapon kick and view bobbing.

## Slowdown

If `r` is at most 100, the look input is multiplied by `0.3 + 0.7 * r / 100`, for both axes. (*run*)

The game also has a setting of 0.6 for the vertical axis, but a bug keeps it from being used.

## Hard lock

Active while all of these are true:

- `r` is at most 50
- the attack button is held and the weapon's clip isn't empty
- the sprint button isn't held
- the look stick is less than about 75% tilted, on each axis

The game runs at 30 steps per second. In every step, the view turns 1 degree towards the target, or exactly to it if it's closer
than that. It turns 4 degrees if it was already locked in the previous step, the look stick isn't touched and the player is
strafing. (*run*)

Vertical look input is added on top of that. Horizontal look input has no effect once the view is on the target. (*run*)

There is no bullet bending: shots go where the view points, plus the normal spread.

## Differences in this mod

- dhewm3 runs 60 steps per second, so each one turns half as far.
- The look stick's own response curve and speed are dhewm3's, because the engine applies them before the mod sees the input.
  The 75% limit is calculated from the `joy_*` settings.
- Aiming exactly at the target stops all look input for a step in the original. Here it uses the normal minimum of 0.3.
- If nothing at all is within 800 units, the original keeps the last slowdown and lock. Here they end.
- Looking at a monster's separate head counts as looking at the monster. The original only accepts the body.
- The original gets weaker if the frame rate drops, because it doesn't account for the length of a step.
