# WASDLOOK

A small DOS patcher that gives the original Doom, Doom II, Final Doom, Heretic, Hexen, Strife, Rise of the Triad, Blake Stone: Aliens of Gold, Blake Stone: Planet Strike, Corridor 7, Wolfenstein 3D and Spear of Destiny modern-style controls:

- **Doom, Doom II and Final Doom:** the mouse only turns left and right. Moving it up or down no longer walks you forward or backward
- **Heretic, Hexen, Strife and Rise of the Triad:** smooth mouselook. The mouse turns, and also looks up and down
- **Blake Stone: Aliens of Gold and Planet Strike:** the mouse only turns, as in Doom
- **Corridor 7, Wolfenstein 3D and Spear of Destiny:** the mouse only turns, as in Doom
- **WASD movement** in all of them, if you want it (`/K`)

It patches the original DOS executables directly. Nothing stays resident in memory, there is no source port involved, and every change can be undone.

There are two versions of the patcher. They do exactly the same thing to the game files:

- `WASDLOOK.COM` runs on plain DOS (and in DOSBox)
- `WASDLOOKW.EXE` is a small Windows program with a window to click through, for Windows XP and later. Use it if you keep your DOS games on a Windows PC, or patch them there before copying them to a DOS machine

## Supported versions

| Game | File | Size in bytes | MD5 |
|---|---|---|---|
| The Ultimate Doom 1.9 | `DOOM.EXE` | 715,493 | `742a5f9953871687341e3794468894d8` |
| Doom II 1.9 | `DOOM2.EXE` | 709,905 | `e2382b7dc47ae2433d26b6e6bc312999` |
| Final Doom 1.9, original release | `DOOM2.EXE` | 722,629 | `f006de4fd282ba61d7d0af41a993f9ba` |
| Final Doom 1.9, re-release (also sold on GOG) | `DOOM2.EXE` | 722,629 | `ccd2769f32b38d74d361085e905d8f9c` |
| Heretic 1.3 | `HERETIC.EXE` | 728,031 | `8f7b6ba0ca9f78f5f9004a3ec946acd1` |
| Hexen 1.1 | `HEXEN.EXE` | 923,019 | `dfe619e8c6e3339359d62cda11e5375b` |
| Strife 1.2 | `STRIFE1.EXE` | 752,691 | `f32f0eeb8ec3ed8e3adb21f5d85d290f` |
| Strife 1.31 (also sold on GOG) | `STRIFE1.EXE` | 753,215 | `5b107e059e128cad6a6f4d7a3cb5e669` |
| Rise of the Triad 1.3, original DOS release | `ROTT.EXE` | 1,151,345 | `fdcff6e5be9f3acdbc00859d6fef1298` |
| Rise of the Triad 1.3, GOG release | `ROTT.EXE` | 1,150,433 | `3717d5c565e2de3c87eb5e8c702f486e` |
| Blake Stone: Aliens of Gold 2.1 (GOG) | `BS_AOG.EXE` | 139,809 | `ca183204b1fe7c450c079335d4cc7beb` |
| Blake Stone: Aliens of Gold 3.0 | `BS_AOG.EXE` | 139,809 | `d2ca55880151dc99862d983bff490954` |
| Blake Stone: Planet Strike 1.01 | `BS_FIRE.EXE` | 144,390 | `ad4be485eb699f7b5185205acaa9d74e` |
| Corridor 7: Alien Invasion, CD version | `CORR7CD.EXE` | 250,776 | `a3490091ed18760ef9b8e34ea15ca34e` |
| Wolfenstein 3D 1.4, id Software release (1993) | `WOLF3D.EXE` | 259,310 | `8ed31fa77d893d8553279af131fdb296` |
| Wolfenstein 3D 1.4g, Apogee (1994) | `WOLF3D.EXE` | 110,715 | `da82afe5e7c8098b1d3d762775d7853a` |
| Wolfenstein 3D 1.4, Activision release (also sold on GOG) | `WOLF3D.EXE` | 108,779 | `ce402023d1c5dc16307c62df639940cb` |
| Spear of Destiny, original DOS release | `SPEAR.EXE` | 112,835 | `0376eedb042a80387391a34b5ca4ce8e` |
| Spear of Destiny, GOG release | `SPEAR.EXE` | 113,418 | `066edc6f078b283101c26e8b412c6576` |

The patcher checks the file size and the bytes it is about to change. If they don't match, it leaves the file alone. If you have an older version, update the game first.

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
| `WASDLOOK /S:n` | Set the up/down look speed, from 1 to 50 (Heretic, Hexen, Strife and Rise of the Triad) |
| `WASDLOOK /I` | Invert up/down look (Heretic, Hexen, Strife and Rise of the Triad) |
| `WASDLOOK /U` | Undo everything |

Options can be combined, for example `WASDLOOK /K /S:6`. You can run the patcher again at any time to change them, without undoing first. If you leave out `/S` or `/I`, they go back to their defaults, so include them every time if you use them. Leaving out `/K` never changes your keys, even if you set them to WASD before. Use `/U` for that.

### On Windows

1. Install the game and run its `SETUP` program as usual (in DOSBox if needed).
2. Start `WASDLOOKW.EXE`. It can live anywhere; it does not need to be in the game directory.
3. Click **Browse...** and pick the game's program file, for example `HERETIC.EXE`. You can also drag the file onto the window, or onto `WASDLOOKW.EXE` itself.
4. The window shows which game and version it found, and whether it is already patched.
5. Choose the options and click **Patch**. Click **Undo** to put everything back.

The options are the same as on DOS: **Set the movement keys to WASD** is `/K`, **Look speed** is `/S`, and **Invert up/down look** is `/I`. The look options are only available for the games that have up/down look. The backups are made in the game directory, with the same names as on DOS, so you can patch on Windows and undo on DOS or the other way round.

### Look speed

`/S` sets how many mouse counts it takes to move the view by one unit, so **lower is faster**:

| Option | Up/down speed |
|---|---|
| `/S:4` | Twice as fast |
| `/S:6` | A third faster |
| `/S:8` | Default |
| `/S:12` | A third slower |
| `/S:16` | Half speed |

This only affects looking up and down. The game's own mouse sensitivity setting changes both turning and looking. In Rise of the Triad, one unit is two of the game's angle units, about a third of a degree, which feels about the same as Heretic at the same setting.

If `SETUP` changes the keys back later, run `WASDLOOK /K` again, with any other options you use.

### Backups

Before changing anything, the patcher saves copies of the originals:

| Original | Backup |
|---|---|
| `DOOM.EXE` | `DOOM.ORG` |
| `DOOM2.EXE` | `DOOM2.ORG` |
| `HERETIC.EXE` | `HERETIC.ORG` |
| `HEXEN.EXE` | `HEXEN.ORG` |
| `STRIFE1.EXE` | `STRIFE1.ORG` |
| `ROTT.EXE` | `ROTT.ORG` |
| `BS_AOG.EXE` | `BS_AOG.ORG` |
| `BS_FIRE.EXE` | `BS_FIRE.ORG` |
| `CORR7CD.EXE` | `CORR7CD.ORG` |
| `WOLF3D.EXE` | `WOLF3D.ORG` |
| `SPEAR.EXE` | `SPEAR.ORG` |
| `DEFAULT.CFG` | `DEFAULT.ORG` |
| `HERETIC.CFG` | `HERCFG.ORG` |
| `HEXEN.CFG` | `HEXCFG.ORG` |
| `STRIFE.CFG` | `STRIFCFG.ORG` |
| `CONFIG.ROT` | `ROTTCFG.ORG` |

`/U` restores the original bytes in the executable, and your previous movement keys if you used `/K`. For Blake Stone, Corridor 7, Wolfenstein 3D and Spear of Destiny, it copies the `.ORG` file back (see below). In these games, `/K` also keeps the keys you had in a small `.KEY` file named after the game (`SPEAR.KEY`, for example), and `/U` puts them back and deletes it. It leaves the `.ORG` files in place.

## Notes

### DOOM

- **Running:** in the Doom games, either Shift key works with the default `key_speed` setting (54).
- **Other mouse buttons:** these are not changed. By default, holding the right button makes the mouse strafe instead of turn, and the middle button walks forward.
- **Cheat codes:** with WASD movement, typing a code that contains W, A, S or D also moves you slightly.
- **"This version of DOOM has been modified":** this message is not caused by the patch. The original game shows it too, whenever extra levels are loaded with `-file`, as with Master Levels. Press Enter to continue.
- **Read-only files:** if the patcher cannot write to the executable, run `ATTRIB -R` on it and try again.
- The DOS versions of Final Doom's two games, TNT: Evilution and The Plutonia Experiment, share one executable, also named `DOOM2.EXE`. The patcher tells it apart from Doom II by itself. Run it in each game's directory. Both releases of Final Doom have the same size and are patched at the same positions.
- Master Levels for Doom II also works, because it runs on Doom II's own `DOOM2.EXE`. Patch that file as usual.

### Blake Stone

These notes apply to both Aliens of Gold and Planet Strike.

- **The executable gets bigger:** `BS_AOG.EXE` and `BS_FIRE.EXE` are compressed with LZEXE, as many DOS games of their time were. The patcher unpacks them into normal executables (about 340 KB instead of 140 KB) and patches that. The unpacked game runs the same.
- **Undo** copies `BS_AOG.ORG` or `BS_FIRE.ORG` back, and puts back the keys you had before `/K`. If the backup is missing, it removes the patch from the unpacked file instead, which also works the same.
- **WASD (`/K`):** the game has no strafe-left and strafe-right keys of its own (you hold the strafe key and turn instead). With `/K`, the patch adds new code so that A and D strafe while the mouse turns, at the same speed as the original keyboard strafing, and faster while running. Holding the strafe key works as before.
- **Q, W and E no longer turn you:** in the original, Q and E turn you 90 degrees left and right, and W turns you around. With `/K` these are removed, so W only walks forward.
- **S no longer turns the sound effects on and off.** Use the sound menu (F4) instead.
- **A and D** have no other use in normal play. A is part of a hidden cheat code (J, A, M, then Tab), which is left as it is.
- **E opens doors and uses things** instead of Space. The game's controls menu doesn't accept Q, W or E, so `/K` sets this directly.
- **The keys are set in the game's config file** (`CONFIG.BS6` for Aliens of Gold, `CONFIG.VSI` for Planet Strike), and in the game's defaults for when there is no `CONFIG.BS6` yet. If you changed the movement keys or the use key in the game's menu, `/K` leaves that one as it is. With your own movement keys, your left and right keys strafe instead of turning.
- `/S` and `/I` do nothing in Blake Stone.
- Blake Stone: Aliens of Gold is supported in its full (registered) versions. The shareware episode is not supported.

### Corridor 7

- **WASD (`/K`)** works as in Blake Stone: A and D strafe while the mouse turns, at the original keyboard strafing speed, and faster while running. Holding the strafe key works as before.
- **The run key only makes you faster.** In the original, holding the run key with the mouse enabled also walks you forward. `/K` removes that, so running works as in the other games. Without `/K` it is left as it is.
- **S's own action moves to Z.** By default S toggles one of the on-screen displays, which would happen every time you walk back. `/K` moves it to Z.
- **The keys are set in `CONFIG.DAT`**, and in the game's defaults for when there is no `CONFIG.DAT` yet. If you changed them in the game's menu, `/K` leaves them as they are. The game's controls menu accepts E, so bind "use" there if you want it on E.
- **Undo** copies `CORR7CD.ORG` back, and puts back the keys you had before `/K`. If the backup is missing, it removes the patch from the file instead, which gives the same original.
- `/S` and `/I` do nothing in Corridor 7.

### Wolfenstein 3D and Spear of Destiny

Wolfenstein 3D 1.4 was released several times with different executables. Three are supported, all full six-episode versions, and all show "V1.4" on the title screen. You can tell them apart by the startup screen:

- **id Software release** (September 1993): id Software's logo on both sides
- **Apogee 1.4g** (October 1994): Apogee's logo on the right. This release has the cheat codes back
- **Activision release**, also the one sold on GOG: Activision's logo on the right. It is built for the 386

Other releases of 1.4, and the shareware executable, are not supported yet.

These notes apply to both games. Spear of Destiny uses `CONFIG.SOD` and `SPEAR.EXE` where Wolfenstein 3D uses `CONFIG.WL6` and `WOLF3D.EXE`.

- **WASD (`/K`)** works as in Blake Stone: A and D strafe while the mouse turns, at the original keyboard strafing speed, and faster while running. Holding the strafe key works as before.
- **No other keys change.** Q, W, E, A, S and D have no actions of their own in normal play. W, E, Q and S are debug keys, but only while Tab is held in the debug mode started with `-goobers`. A is part of a hidden message (B, A and T together), and D of the credits screen shown when I and D are held at startup. Both are left as they are.
- **Use key:** the game's controls menu accepts any key, so bind "open" to E there if you want it.
- **The movement keys are set in `CONFIG.WL6`**, and in the game's defaults for when there is no `CONFIG.WL6` yet. If you changed them in the game's menu, `/K` leaves them as they are. With your own movement keys, your left and right keys strafe instead of turning.
- **Keys you set yourself:** if the movement keys are already WASD, `/K` says so and leaves them. `/U` puts back whatever you had, so your own WASD stays WASD.
- **The executable gets bigger,** except Wolfenstein 3D's id Software release: the others are compressed with LZEXE, like Blake Stone's, so the patcher unpacks them (from about 110 KB to between 250 and 290 KB). The unpacked game runs the same.
- **Undo** copies the `.ORG` file back, and puts back the keys you had before `/K`. If the backup is missing, it removes the patch from the file instead, which also works the same.
- **Spear of Destiny's question from the manual** is not affected.
- `/S` and `/I` do nothing in these games.
- Spear of Destiny is supported in its original DOS release, the one that asks a question from the manual before you can play, and in the GOG release, which also comes with GOG's Wolfenstein 3D. The mission packs are also supported since they use the same `SPEAR.EXE` (at least on the GOG release).

### Heretic and Hexen

- **Look range:** the limits are the game's own, the same as with the look keys. The look keys and the center-view key still work.
- **Tilted view:** the engine shifts the picture instead of really tilting it, so walls always stay vertical.
- **Autoaim** is not changed.
- **Landing:** the original games center the view when you land (in Hexen, after every jump). The patch turns this off in normal single-player games.
- **Jumping in Hexen:** the default jump key is `/`, which is awkward if you use WASD. You can change `key_jump` in `HEXEN.CFG`, or jump with a mouse button by setting `mouseb_jump` (0 = left, 1 = right, 2 = middle).
- **Multiplayer and demo recording:** mouselook works in steps of 5 units instead of smoothly, because it has to go through the game's original look command. This is meant to keep demos and network games compatible with unpatched copies. The view also centers on landing, as in the original.

### Strife

- **Mouselook** works as in Heretic, within the game's own limits, and at the same speed for the same `/S`. The look keys and the center-view key still work. Moving the mouse stops a centering that is under way.
- **Running** no longer centers the view. In the original, holding the run key centers it on every tic, which would undo the mouse all the time. This is removed in all games, network games included, because it only changes what your own keys send.
- **Landing** centers the view in the original. The patch turns this off in single-player games.
- **WASD (`/K`)** sets `key_up`, `key_down`, `key_strafeleft` and `key_straferight` in `STRIFE.CFG`. Strife has its own keys on A and W, so these move too: Jump from A to Space, Use from Space to E, and Mission (the objectives screen) from W to M.
- **Multiplayer and demo recording:** mouselook works through the game's own look-up and look-down buttons, in steps of 6 units, at most one per tic. This is meant to keep demos and network games compatible with unpatched copies. Landing centers the view as in the original. During demo playback the mouse does nothing.
- **Versions:** both 1.2 and 1.31 are supported. GOG sells 1.31, the last update.

### Rise of the Triad

- **Mouselook** moves the view within the game's own limits, 30 degrees up and down. The mouse no longer walks you, and moving it up or down no longer makes you run.
- **Turning while looking:** the original game halves whichever mouse motion is smaller, so that walking and turning don't mix. The patch removes this, so turning and looking work at full speed together.
- **Look keys:** the look-up and look-down keys still work as in the original. They tilt the view while held, and it returns to straight ahead when you let go.
- **The aim button** (A, or X after `/K`) made the mouse tilt the view while held. The mouse now always does that. Pressing the aim button without moving still centers the view, as in the original.
- **Landing and falling:** in the original, the view centers when you land and tilts down while you fall. The patch turns both off in single-player games, so the view stays where you put it.
- **WASD (`/K`)** sets Forward, Backward, StrafeLeft and StrafeRight to W, S, A and D in `CONFIG.ROT`. The game has its own strafe keys, so no extra code is needed. Aim was on A, so it moves to X, and Use moves from Space to E. If your keys were already set that way, `/K` leaves the file alone.
- **Multiplayer and demos:** the mouse moves the view through the game's own aim buttons instead, in steps of 4 angle units, at most one step per control update. This keeps network games and demos compatible with unpatched copies. Landing and falling work as in the original. During demo playback the mouse does nothing.
- **Undo** puts back the keys from `ROTTCFG.ORG`, except any you have changed since.

## Testing

| Game | Status |
|---|---|
| Doom, Doom II, Master Levels, Final Doom | Played in DOSBox |
| Heretic | Played in DOSBox, including recording a demo and replaying it on the unpatched game |
| Hexen, including Deathkings of the Dark Citadel | Played in DOSBox |
| Strife 1.2 and 1.31 | Played in DOSBox |
| Rise of the Triad 1.3: original DOS and GOG releases | Played in DOSBox |
| Blake Stone: Aliens of Gold 2.1 and 3.0 | Played in DOSBox |
| Blake Stone: Planet Strike 1.01 | Played in DOSBox |
| Corridor 7, CD version | Played in DOSBox |
| Wolfenstein 3D 1.4: id Software, Apogee 1.4g and GOG | Played in DOSBox |
| Spear of Destiny: original DOS and GOG releases | Played in DOSBox |

Multiplayer and real DOS hardware have not been tested. On plain DOS, load a mouse driver such as CTMOUSE before starting the game.

The Windows version produces the same files as the DOS version (checked by running both on every supported game). Its window has not yet been tested on a real Windows PC.

## Compiling from source

You need [Open Watcom v2](https://github.com/open-watcom/open-watcom-v2), which can produce DOS and Windows programs from Linux, Windows or DOS.

The source is in four C files:

| File | Contents |
|---|---|
| `WLCORE.C`, `WLCORE.H` | The patching engine, shared by both versions |
| `WASDLOOK.C` | The DOS command line program |
| `WASDLOOKW.C` | The Windows program |
| `HOOKS.H` | The mouselook and strafing code that gets added to the games (generated, see below) |

With Open Watcom installed and its environment set up, build the DOS version with:

```
wcl -cc -0 -os -wx -mt -bcl=com WASDLOOK.C WLCORE.C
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

wcl -cc -0 -os -wx -mt -bcl=com WASDLOOK.C WLCORE.C
mv WASDLOOK.com WASDLOOK.COM
rm -f *.o
```

### The Windows version

Build it with:

```
wcl386 -cc -bt=nt -l=nt_win -os -wx WASDLOOKW.C WLCORE.C comdlg32.lib shell32.lib
```

On Linux, add the Windows headers to `INCLUDE` first, and rename the result:

```sh
export INCLUDE="$WATCOM/h:$WATCOM/h/nt"
wcl386 -cc -bt=nt -l=nt_win -os -wx WASDLOOKW.C WLCORE.C comdlg32.lib shell32.lib
mv WASDLOOKW.exe WASDLOOKW.EXE
rm -f *.o
```

| Option | Meaning |
|---|---|
| `-bt=nt` | Compile for 32-bit Windows |
| `-l=nt_win` | Link as a Windows program with a window, not a console program |

The program uses only Windows functions that exist since Windows 95 and NT 4, so it runs on Windows XP and everything newer.

### Changing the mouselook code

`HOOKS.H` is generated from `HOOKS.ASM`, the code that gets added to Heretic and Hexen, `STRIFE.ASM` and `ROTT.ASM`, the mouselook code for Strife and Rise of the Triad, `BLAKE.ASM`, the strafing code for both Blake Stone games, `CORR7.ASM`, the strafing code for Corridor 7, and `WOLF3D.ASM`, the strafing code for Wolfenstein 3D and Spear of Destiny. You only need this step if you change one of them. It requires Python 3 and [NASM](https://www.nasm.us/):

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

### Strife

Strife runs on the Doom engine. Like Heretic, it can already look up and down: the player's `pitch` goes from -110 to 90, in the same units as Heretic, and the look keys move it by 6 per tic through bits in the tic command. There is no field in the tic command for a finer amount.

The patch adds about 300 bytes of code, `STRIFE.ASM`, in the unused space after the end of the game's code, and changes three places:

| Where | Change |
|---|---|
| `G_BuildTiccmd` | `forward += mousey;` calls `hook_tic` instead. In single player it moves `pitch` directly. In network games and demo recording, it presses the game's own look buttons |
| `G_BuildTiccmd` | The run key no longer presses the center-view button (four NOPs) |
| `P_ZMovement` | Landing calls `hook_land`, which skips centering the view in single player |

Both versions have this code at the same addresses, except the landing code. See the comments in `STRIFE.ASM` for the details.

### Rise of the Triad

Rise of the Triad is a 32-bit DOS/4GW game, like Doom. It can already tilt the view: each player has a "horizon", the angle the view rests at, and the view follows it. The aim button and the look keys move it.

The patch adds about 430 bytes of code, `ROTT.ASM`, in the unused space after the end of the game's code, and changes six places:

| Where | Change |
|---|---|
| `PollMouseMove` | The vertical motion goes to `hook_mouse` instead of forward movement and running. Neither motion is halved any more |
| `PollControls` | Calls `hook_move` before `PollMove`. In single player it moves the horizon and the view directly. In network games and demo recording, it presses the game's own aim buttons |
| `PlayerTiltHead` | Calls `hook_land` and `hook_fall`, which skip centering the view on landing and tilting it while falling, in single player only |

The game's menu also calls `PollMouseMove`, only to throw away mouse motion, so `hook_mouse` just keeps the latest reading, and `hook_move` uses it during play.

Both releases have this code at the same addresses. They differ in two variable addresses and the size of the code. See the comments in `ROTT.ASM` for the details.

### Blake Stone

Blake Stone uses the Wolfenstein 3D engine. Its `PollMouseMove` function adds the mouse's vertical motion to the forward movement in two places, one for walking and one for running. Each is a four-byte `add [controly], ax`, which the patcher replaces with four NOPs.

Because the executable is compressed, the patcher first unpacks it with its own LZEXE 0.91 unpacker. A file it doesn't know is never changed.

| Version | Offsets in the unpacked file |
|---|---|
| Aliens of Gold 2.1 | `0x17CCA`, `0x17D0E` |
| Aliens of Gold 3.0 | `0x17CD2`, `0x17D16` |
| Planet Strike 1.01 | `0x180CC`, `0x18110` |

With `/K`, the patcher also:

- removes the four places in `PollKeyboardMove` where the left and right keys turn the player
- replaces the first 137 bytes of `ControlMovement` with `BLAKE.ASM`, which reads the left and right keys itself and strafes with them, then lets the mouse turn. The original strafing and turning code is reused unchanged after it
- removes the quick turns on Q, W and E, and the sound toggle on S, in `CheckKeys`
- sets the default movement keys to WASD, and the use key to E

The keyboard strafing is turned off during demo playback, so the game's demos play as recorded.

Every state of the file (original, unpacked, mouse only, WASD) is recognized by its size and CRC-32, with the patch sites counted as original, and then by the bytes at each site.

### Corridor 7

Corridor 7 also uses the Wolfenstein 3D engine, and its executable is not compressed. Its `PollMouseMove` adds the vertical mouse motion to the forward movement in one place, a four-byte `add [controly], ax` at offset `0xCFD8`, which the patcher replaces with four NOPs. The file is recognized the same way as Blake Stone's.

With `/K`, the patcher also:

- removes the four places in `PollKeyboardMove` where the left and right keys turn the player
- removes the forward movement that `PollMouseMove` adds while the run key is held
- replaces the first 150 bytes of the strafing code in `ControlMovement` with `CORR7.ASM`. Like `BLAKE.ASM`, it strafes with the left and right keys and then lets the mouse turn. On the levels where the game uses its own speed function, the original speed calculation is reused
- sets the default movement keys to WASD, and moves the default for S's action to Z

### Wolfenstein 3D and Spear of Destiny

`PollMouseMove` adds the vertical mouse motion to the forward movement in one place, a four-byte `add [controly], ax`, which the patcher replaces with four NOPs. The files are recognized the same way as Blake Stone's.

| Version | Offset, after unpacking |
|---|---|
| Wolfenstein 3D, id Software release | `0xFBAB` |
| Wolfenstein 3D 1.4g, Apogee | `0xF4A4` |
| Wolfenstein 3D, GOG | `0xF6AF` |
| Spear of Destiny, original DOS release | `0xF3B2` |
| Spear of Destiny, GOG | `0x10186` |

With `/K`, the patcher also:

- changes the four places in `PollKeyboardMove` where the left and right keys turn the player, so they add to a word of their own instead (the keyboard state entry for scan code 127, which no key uses). The game still scales them by the frame time and the run key
- replaces the strafing code at the start of `ControlMovement` with `WOLF3D.ASM` (115 bytes, or 106 in the GOG builds). It reads and clears that word, strafes with it, and then lets the mouse turn. The original speed calculation is reused, except in the GOG builds, which do it with 386 instructions, as their original code does
- sets the default movement keys to WASD

Demo playback never reads the keyboard, so the game's demos play as recorded.

### Keys

With `/K`, the patcher sets four scancodes in the `.CFG` file of the Doom games, Heretic and Hexen, and also in the executable's built-in defaults, which the game uses when there is no `.CFG` file:

| Setting | Original | Patched |
|---|---|---|
| `key_up` | 72 (Up arrow) | 17 (W) |
| `key_down` | 80 (Down arrow) | 31 (S) |
| `key_strafeleft` | 51 (`,`) | 30 (A) |
| `key_straferight` | 52 (`.`) | 32 (D) |

Strife's `STRIFE.CFG` and built-in defaults get seven:

| Setting | Original | Patched |
|---|---|---|
| `key_up` | 72 (Up arrow) | 17 (W) |
| `key_down` | 80 (Down arrow) | 31 (S) |
| `key_strafeleft` | 51 (`,`) | 30 (A) |
| `key_straferight` | 52 (`.`) | 32 (D) |
| `key_jump` | 30 (A) | 57 (Space) |
| `key_mission` | 17 (W) | 50 (M) |
| `key_use` | 57 (Space) | 18 (E) |

Rise of the Triad's `CONFIG.ROT` and built-in defaults get six:

| Setting | Original | Patched |
|---|---|---|
| `Forward` | 72 (Up arrow) | 17 (W) |
| `Backward` | 80 (Down arrow) | 31 (S) |
| `StrafeLeft` | 51 (`,`) | 30 (A) |
| `StrafeRight` | 52 (`.`) | 32 (D) |
| `Aim` | 30 (A) | 45 (X) |
| `Use` | 57 (Space) | 18 (E) |

## License

WASDLOOK is released under the [MIT License](LICENSE). This covers the patcher only, not the games.

## Disclaimer

This is an unofficial fan project, not affiliated with or endorsed by id Software, Raven Software, Rogue Entertainment or Apogee Software. All game names are trademarks of their respective owners. Use it at your own risk.
