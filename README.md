# WASDLOOK

A small DOS patcher that gives the original Doom and Doom II modern-style controls:

- **WASD** to move and strafe
- **Mouse only turns left and right**: moving it up or down no longer walks you forward or backward

It patches the original DOS executables directly. Nothing stays resident in memory, there is no source port involved, and every change can be undone.

This does not add vertical aiming.

## Supported versions

| Game | File | Size in bytes | MD5 |
|---|---|---|---|
| The Ultimate Doom 1.9 | `DOOM.EXE` | 715,493 | `742a5f9953871687341e3794468894d8` |
| Doom II 1.9 | `DOOM2.EXE` | 709,905 | `e2382b7dc47ae2433d26b6e6bc312999` |

The patcher checks the file size and the bytes it is about to change. If they don't match, it leaves the file alone. If you have an older version, update it to 1.9 first.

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
| `WASDLOOK` | Set WASD movement and make the mouse only turn |
| `WASDLOOK /M` | Change only the mouse, keep your current keys |
| `WASDLOOK /U` | Undo everything |

If `SETUP` changes the keys back later, run `WASDLOOK` again.

### Backups

Before changing anything, the patcher saves copies of the originals:

| Original | Backup |
|---|---|
| `DOOM.EXE` | `DOOM.ORG` |
| `DOOM2.EXE` | `DOOM2.ORG` |
| `DEFAULT.CFG` | `DEFAULT.ORG` |

`/U` restores the original bytes in the executable and your previous movement keys. It leaves the `.ORG` files in place.

## Notes

- **Running:** either Shift key works with the default `key_speed` setting (54).
- **Other mouse buttons:** these are not changed. By default, holding the right button makes the mouse strafe instead of turn, and the middle button walks forward.
- **Cheat codes:** typing a code that contains W, A, S or D also moves you slightly.
- **Read-only files:** if the patcher cannot write to the executable, run `ATTRIB -R DOOM.EXE` (or `DOOM2.EXE`) and try again.
- **Testing:** tested in DOSBox. It has not been tested on real DOS hardware yet. On plain DOS, load a mouse driver such as CTMOUSE before starting the game.

## Compiling from source

The whole program is one C file, `WASDLOOK.C`. It is built with [Open Watcom v2](https://github.com/open-watcom/open-watcom-v2), which can produce DOS programs from Linux, Windows or DOS.

With Open Watcom installed and its environment set up, run:

```
wcl -0 -os -wx -mt -bcl=com WASDLOOK.C
```

This creates a 16-bit `.COM` file.

| Option | Meaning |
|---|---|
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

wcl -0 -os -wx -mt -bcl=com WASDLOOK.C
mv WASDLOOK.com WASDLOOK.COM
```

The released `WASDLOOK.COM` was built this way.

## How it works

### Mouse

On every game tic, Doom's `G_BuildTiccmd` function adds the vertical mouse motion to the player's forward movement:

```c
forward += mousey;
```

In both executables this compiles to a single two-byte instruction, which the patcher replaces with two NOPs:

| | Bytes | Instruction |
|---|---|---|
| Original | `01 C5` | `add ebp, eax` |
| Patched | `90 90` | `nop` / `nop` |

| File | Offset |
|---|---|
| `DOOM.EXE` | `0x62199` |
| `DOOM2.EXE` | `0x61F79` |

The horizontal motion is handled separately, so turning is not affected.

### Keys

The patcher sets four scancodes in `DEFAULT.CFG`, and also in the executable's built-in defaults, which the game uses when there is no `DEFAULT.CFG`:

| Setting | Original | Patched |
|---|---|---|
| `key_up` | 72 (Up arrow) | 17 (W) |
| `key_down` | 80 (Down arrow) | 31 (S) |
| `key_strafeleft` | 51 (`,`) | 30 (A) |
| `key_straferight` | 52 (`.`) | 32 (D) |

## License

WASDLOOK is released under the [MIT License](LICENSE). This covers the patcher only, not the games.

## Disclaimer

This is an unofficial fan project, not affiliated with or endorsed by id Software. Doom and Doom II are trademarks of their respective owner. Use it at your own risk.
