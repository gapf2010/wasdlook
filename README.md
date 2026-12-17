# WASDLOOK

A small DOS patcher that gives the original Doom, Doom II, Final Doom, Heretic and Hexen modern-style controls:

- **Doom, Doom II and Final Doom:** the mouse only turns left and right. Moving it up or down no longer walks you forward or backward
- **Heretic and Hexen:** smooth mouselook. The mouse turns, and also looks up and down
- **WASD movement** in all of them, if you want it (`/K`)

It patches the original DOS executables directly. Nothing stays resident in memory, there is no source port involved, and every change can be undone.

## Supported versions

| Game | File | Size in bytes | MD5 |
|---|---|---|---|
| The Ultimate Doom 1.9 | `DOOM.EXE` | 715,493 | `742a5f9953871687341e3794468894d8` |
| Doom II 1.9 | `DOOM2.EXE` | 709,905 | `e2382b7dc47ae2433d26b6e6bc312999` |
| Final Doom 1.9, original release | `DOOM2.EXE` | 722,629 | `f006de4fd282ba61d7d0af41a993f9ba` |
| Final Doom 1.9, re-release (also sold on GOG) | `DOOM2.EXE` | 722,629 | `ccd2769f32b38d74d361085e905d8f9c` |
| Heretic 1.3 | `HERETIC.EXE` | 728,031 | `8f7b6ba0ca9f78f5f9004a3ec946acd1` |
| Hexen 1.1 | `HEXEN.EXE` | 923,019 | `dfe619e8c6e3339359d62cda11e5375b` |

The patcher checks the file size and the bytes it is about to change. If they don't match, it leaves the file alone. If you have an older version, update the game first.

The DOS versions of Final Doom's two games, TNT: Evilution and The Plutonia Experiment, share one executable, also named `DOOM2.EXE`. The patcher tells it apart from Doom II by itself. Run it in each game's directory. Both releases of Final Doom have the same size and are patched at the same positions.

Master Levels for Doom II also works, because it runs on Doom II's own `DOOM2.EXE`. Patch that file as usual.

No game files are included. You need your own copy of the games.

## Usage

1. Install the game and run its `SETUP` program as usual.
2. Copy `WASDLOOK.COM` into the game directory.
3. Run it from that directory:

   ```
   WASDLOOK
   ```

4. Start the game normally. You only need to patch once.

| Command | Effect |
|---|---|
| `WASDLOOK` | Set the new mouse behavior. Your keys are not changed |
| `WASDLOOK /K` | Same, and also set the movement keys to WASD |
| `WASDLOOK /S:n` | Set the up/down look speed, from 1 to 50 (Heretic and Hexen) |
| `WASDLOOK /I` | Invert up/down look (Heretic and Hexen) |
| `WASDLOOK /U` | Undo everything |

Options can be combined, for example `WASDLOOK /K /S:6`. You can run the patcher again at any time to change them, without undoing first. If you leave out `/S` or `/I`, they go back to their defaults, so include them every time if you use them. Leaving out `/K` never changes your keys, even if you set them to WASD before. Use `/U` for that.

### Look speed

`/S` sets how many mouse counts it takes to move the view by one unit, so **lower is faster**:

| Option | Up/down speed |
|---|---|
| `/S:4` | Twice as fast |
| `/S:6` | A third faster |
| `/S:8` | Default |
| `/S:12` | A third slower |
| `/S:16` | Half speed |

This only affects looking up and down. The game's own mouse sensitivity setting changes both turning and looking.

If `SETUP` changes the keys back later, run `WASDLOOK /K` again, with any other options you use.

### Backups

Before changing anything, the patcher saves copies of the originals:

| Original | Backup |
|---|---|
| `DOOM.EXE` | `DOOM.ORG` |
| `DOOM2.EXE` | `DOOM2.ORG` |
| `HERETIC.EXE` | `HERETIC.ORG` |
| `HEXEN.EXE` | `HEXEN.ORG` |
| `DEFAULT.CFG` | `DEFAULT.ORG` |
| `HERETIC.CFG` | `HERCFG.ORG` |
| `HEXEN.CFG` | `HEXCFG.ORG` |

`/U` restores the original bytes in the executable, and your previous movement keys if you used `/K`. It leaves the `.ORG` files in place.

## Notes

- **Running:** in the Doom games, either Shift key works with the default `key_speed` setting (54).
- **Other mouse buttons:** these are not changed. By default, holding the right button makes the mouse strafe instead of turn, and the middle button walks forward.
- **Cheat codes:** with WASD movement, typing a code that contains W, A, S or D also moves you slightly.
- **"This version of DOOM has been modified":** this message is not caused by the patch. The original game shows it too, whenever extra levels are loaded with `-file`, as with Master Levels. Press Enter to continue.
- **Read-only files:** if the patcher cannot write to the executable, run `ATTRIB -R` on it and try again.

### Heretic and Hexen

- **Look range:** the limits are the game's own, the same as with the look keys. The look keys and the center-view key still work.
- **Tilted view:** the engine shifts the picture instead of really tilting it, so walls always stay vertical.
- **Autoaim** is not changed.
- **Landing:** the original games center the view when you land (in Hexen, after every jump). The patch turns this off in normal single-player games.
- **Jumping in Hexen:** the default jump key is `/`, which is awkward if you use WASD. You can change `key_jump` in `HEXEN.CFG`, or jump with a mouse button by setting `mouseb_jump` (0 = left, 1 = right, 2 = middle).
- **Multiplayer and demo recording:** mouselook works in steps of 5 units instead of smoothly, because it has to go through the game's original look command. This is meant to keep demos and network games compatible with unpatched copies. The view also centers on landing, as in the original.

## Testing

| Game | Status |
|---|---|
| Doom, Doom II, Master Levels, Final Doom | Played in DOSBox |
| Heretic | Played in DOSBox, including recording a demo and replaying it on the unpatched game |
| Hexen, including Deathkings of the Dark Citadel | Played in DOSBox |

Multiplayer and real DOS hardware have not been tested. On plain DOS, load a mouse driver such as CTMOUSE before starting the game.

## Compiling from source

You need `WASDLOOK.C` and `HOOKS.H`, and [Open Watcom v2](https://github.com/open-watcom/open-watcom-v2), which can produce DOS programs from Linux, Windows or DOS.

With Open Watcom installed and its environment set up, run:

```
wcl -cc -0 -os -wx -mt -bcl=com WASDLOOK.C
```

This creates a 16-bit `.COM` file.

| Option | Meaning |
|---|---|
| `-cc` | Compile as C (on Linux, Open Watcom treats an uppercase `.C` file as C++) |
| `-0` | Generate 8086 code |
| `-os` | Optimize for size |
| `-wx` | Enable all warnings |
| `-mt` | Tiny memory model |
| `-bcl=com` | Compile and link as a DOS `.COM` program |

### Example on 64-bit Linux

Adjust the path to wherever you installed or extracted Open Watcom:

```sh
export WATCOM="$HOME/open-watcom"
export PATH="$WATCOM/binl64:$PATH"
export INCLUDE="$WATCOM/h"

wcl -cc -0 -os -wx -mt -bcl=com WASDLOOK.C
mv WASDLOOK.com WASDLOOK.COM
```

### Changing the mouselook code

`HOOKS.H` is generated from `HOOKS.ASM`, the code that gets added to Heretic and Hexen. You only need this step if you change it. It requires Python 3 and [NASM](https://www.nasm.us/):

```
python3 mkhooks.py
```

## How it works

### Doom, Doom II and Final Doom

On every game tic, Doom's `G_BuildTiccmd` function adds the vertical mouse motion to the player's forward movement:

```c
forward += mousey;
```

In all of these executables this compiles to a single two-byte instruction (`01 C5`, `add ebp, eax`), which the patcher replaces with two NOPs. It is at offset `0x62199` in `DOOM.EXE`, `0x61F79` in Doom II's `DOOM2.EXE` and `0x62A79` in Final Doom's. The horizontal motion is handled separately, so turning is not affected.

### Heretic and Hexen

These games can already draw the view looking up or down, but only the keyboard controls it. The patch removes the same `forward += mousey;` and adds about 300 bytes of code in the unused space after the end of the game's own code. Three places in the game now call it:

| Hook | Where | What it does |
|---|---|---|
| `hook_tic` | `G_BuildTiccmd` | Turns vertical mouse motion into view units and stores them in the tic command |
| `hook_move` | `P_MovePlayer` | Applies them to the player's view, within the game's limits |
| `hook_land` | Landing code | Skips centering the view |

By default, eight mouse counts move the view by one unit (see `/S`), and fractions are carried over to the next tic. One unit is one pixel at full view size.

The tic command has no field for this, so in single player the value travels in `consistancy`, which only network games use. See the comments in `HOOKS.ASM` for the details.

### Keys

With `/K`, the patcher sets four scancodes in the `.CFG` file, and also in the executable's built-in defaults, which the game uses when there is no `.CFG` file:

| Setting | Original | Patched |
|---|---|---|
| `key_up` | 72 (Up arrow) | 17 (W) |
| `key_down` | 80 (Down arrow) | 31 (S) |
| `key_strafeleft` | 51 (`,`) | 30 (A) |
| `key_straferight` | 52 (`.`) | 32 (D) |

## License

WASDLOOK is released under the [MIT License](LICENSE). This covers the patcher only, not the games.

## Disclaimer

This is an unofficial fan project, not affiliated with or endorsed by id Software or Raven Software. All game names are trademarks of their respective owners. Use it at your own risk.
