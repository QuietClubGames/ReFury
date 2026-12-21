# ReFury: working notes

The project diary for the Fatal Fury: Wild Ambition recomp: what was found, how, and what is still open.
The board-level background is in the sister projects' diaries, `D:\Buriki\NOTES.md` (most of the hardware)
and `D:\SamSho 64\NOTES.md` (the fighting-game work this tree comes from).

## 2026-11-26: start

### What the project is

Same kind of PC version as ReBuriki, ReSho 64 and ReBusters 2nd: N64Recomp translates the game's VR4300
code, the runtime stands in for the HNG64 board (ports of MAME's driver), the D3D11 front end gives the
pause menu, enhanced 3D, widescreen, controls and rollback netplay, and `Setup.exe` builds the game on the
player's PC from their own `fatfurwa.zip` and `hng64.zip`. The owner named it **ReFury** and wants it to
look, install and play like the other recomps.

The owner's choice: **arcade version only.** The PlayStation version's extras are parked (see the end).

### How the tree was made

Copied from `D:\SamSho 64` (the source files its `.gitignore` would keep, minus its `mash*.txt` test
scripts), because it is the newest fighter and keeps its names in one place. `third_party` is a folder
link to `D:\Buriki\third_party`, as in SamSho 64 and Beast Busters.

Done in the copy:

- Names: `product.h` and `tools/install/product.py` say ReFury / Fatal Fury: Wild Ambition / `fatfurwa`.
  Every `sams64` became `fatfurwa` and every `SAMS64_` environment variable `FATFURWA_`.
  `recomp/sams64.toml` is now `recomp/fatfurwa.toml`.
- ROM loading follows MAME's `ROM_START(fatfurwa)`, which has the same layout as buriki: 8 MB scroll and
  sprite chips (64 MB regions), one bank of three vertex chips, four sound chips (`video.cpp`,
  `video3d.cpp`, `sound.cpp`, `hw.cpp`, `tools/build_image.py`).
- The installer's checksum table (`build_from_rom.py`) lists fatfurwa rev. A's files, including the four
  `default_nvram_*` files (see below). Its messages, the packaged README and Setup's header name the game.
- The netplay build string is now "ReFury netplay 1", so a ReFury never links with a ReSho 64.
- The SamSho 64-only data is emptied, keeping each file's explanation: `tools/data/functions_game.txt`,
  `tools/extra_functions.txt`, `tools/manual_jump_tables.txt`, `tools/widescreen_choices.txt`,
  `tools/widescreen_moments.txt` and `recomp/runtime/wide_kinds.inc` (one dummy entry keeps the array
  valid). `functions_bios.txt` and `bios_seeds.txt` are kept: the BIOS is the same.
- `.gitignore` also keeps out `*.cue`, `*.STR` and `*.XA` (the PS1 disc and anything taken from it).

### What is known about the game

From the program ROM (put together the way MAME's `ROM_LOAD32_WORD_SWAP` does):

- Header text "Garou Densetsu 64"; builds dated 1999/01/05 ("Program by JKR").
- The name table (at 0x87084 in the 16 MB program) lists 13 entries after a "DUMMY NAME": Terry Bogard,
  Andy Bogard, Joe Higashi, Mai Shiranui, Geese Howard, Kim Kaphwan, Billy Kane, Ryuji Yamazaki, Raiden,
  Toji Sakata, Li Xiangfei, Tsugumi Sendo and "Geese Howard2" (the boss version). Geese and Xiangfei are
  hidden in the arcade.

From MAME's driver (`third_party/mame/src/mame/snk/hng64.cpp`, `hng64_v.cpp`), the things that differ from
the other HNG64 games:

1. **Picture: 512x432 at 61.651673 Hz** (`hng64_v.cpp` ~1415, tcram 0x08 = `0200 01b0`). Every other
   game is 512x448 at 59.43 Hz. MAME says the 61.65 Hz is not verified. Both numbers are written into
   the runtime in many places (see the list below).
2. **Raster interrupt (irq level 1) splits the tilemaps for the floor** (`hng64.cpp` ~2193,
   `hng64_v.cpp` ~645): a tilemap's enable bit is changed part-way down the screen. Our runtime doesn't
   generate this interrupt and draws the whole frame at vblank (ReBuriki's notes), so the floor will need
   either the interrupt plus per-line drawing, or the split done by the runtime. This is the first real
   hardware work.
3. **Save memory has to come from `default_nvram_<region>`**: MAME's ROM_START comment says the game
   doesn't set its EEPROM up by itself, and each region needs different defaults. Setup now checks
   those files; the runtime doesn't use them yet.
4. A write of 0x40 to system register 0x111c "most notably causes TLBL error in fatfurwa" (`hng64.cpp`
   ~2155).
5. The intro uses the framebuffer scroll/scale registers, a full-screen blended tilemap 0, the second
   fade pair (a bit it turns on only while fading) and 3D palette/matrix state for the helicopter shot.
6. Sound driver version 1.14 (ReBuriki's game has 1.15).
7. MAME marks the set IMPERFECT_GRAPHICS and IMPERFECT_SOUND. The sound chip's echo isn't emulated
   anywhere (as in the other recomps).

### To do, roughly in order

1. ~~Function discovery~~, ~~`fatfurwa.toml`~~, ~~`kernel.cpp`~~ and ~~boot~~: done the same day (next
   section). ~~Compare frames with MAME~~: done (section "against MAME"). ~~Boot with each BIOS region~~:
   done (section "regions and violence").
2. ~~Title screen, coin and start, then a fight~~: done (the section after next).
3. **Window build**: runs (section "save memory, picture, frame rate"). **Needs a person to play it and
   listen.**
4. (kept for the numbering below)
5. ~~432 lines and the frame rate~~: done (same section). Frame rate kept at 59.43 Hz, not MAME's
   61.65; one setting in `product.h` if a real board says otherwise.
6. ~~Raster interrupt and the floor split~~: done (section "the floor"). The exact row against MAME: not
   possible the easy way, as the attract demo picks a different fight in MAME (its real clock against the
   headless run's fixed one); no seam in either (section "regions and violence").
7. ~~Default save memory~~: done (same section). ~~Switching region with an existing `nvram.bin`~~:
   the game doesn't mind (section "checks while the owner was away").
8. **Game-specific runtime bits still SamSho 64's** (all marked or listed here):
   - ~~`hw.cpp` game-option table~~, ~~first-boot violence default~~, ~~`netplay.cpp` `WAIT_SP`~~,
     ~~controls~~, ~~`hw.cpp` leftovers~~: done (sections "arcade options, controls..." and "checks
     while the owner was away").
   - ~~`menu_art.cpp`~~: done (section "menu art").
   - ~~The menu's Widescreen page lists SamSho's pictures~~, ~~health bars~~, ~~the right-edge patch~~:
     done (section "widescreen").
   - ~~`video3d.cpp` arena detection by camera window~~: never fires here (the game sends only the full
     window and the intro's letterbox); comments say so, the floor tilemap decides.
   - ~~`video.cpp` fight HUD positions~~: done (section "widescreen"). The per-kind full-screen picture list
     (`wide_kinds.inc`) stays empty: one menu row covers them all.
   - ~~Controls and the Rules/Game pages~~: done earlier.
   - ~~Comments~~: the ones left that name SamSho 64 say where something came from; the window's class name
     is now ReFuryWindow.
9. ~~**Unlock Geese and Xiangfei**~~: the owner chose to add it; done (section "Li Xiangfei"). Geese was
   never locked on this version (a hidden box right of Billy).
10. Setup art and icon (`setup_art.png`, `icon_art.png` in the root): the owner's to supply. ~~Git
    history~~ and ~~an installer test~~: done (Setup works end to end, section "checks while the owner
    was away").

## 2026-11-26: function discovery and first boot

**How the game loads** (like Buriki One, unlike SamSho 64's own loader): the cart header
(+0x50..0x5C = 04008000 00008000 00100000 80008000) has the BIOS copy one 4 MB block, cart 0x8000 ->
RAM 0x8000, and jump to 0x80008000. The entry code sets sp = 0x80008000 and gp = 0x800915D0, copies the
0x200-byte exception handler 0x800080B0 to the vector at 0x80000180, clears 0x80089D10-0x800F21AF and
calls main at 0x80039DAC. Code is 0x80008000-0x800768A0 (last `jr ra` at 0x80076890); data follows,
starting with the random-number table at 0x800768A0. `tools/build_image.py` now builds the RAM image
this way and checks the header and the entry code; `tools/sections.py` has the one code range.

**Function discovery**: Ghidra (the `SeedAndExport.java` step of `build_recomp.ps1 -Ghidra`, seeded
with the entry, main and the exception handler in `tools/extra_functions.txt`) found 1267 functions.

**Hand-written CPU functions** (`kernel.cpp`, `[patches] ignored`): 13. Most have a twin in Buriki One:
- 800080B0 exception handler: pushes 0x48 + 0x18 and calls the dispatcher **0x80008CA0** for an
  interrupt. `hw_events` now does that by hand, Buriki's way (SamSho's version had SamSho's handler
  table built in).
- 800085A0 crash screen, 80009BF0 TLB write, 80009CC0 random numbers (reads Count): as Buriki's
  800C2420, 800C5C90 and 800C5D30.
- 800083A0, 800083D4, 80008450, 80008494, 800084BC: FPU control, cache mode and cache flushes (no-ops,
  except the registers two of them leave behind).
- `find_kernel_funcs.py` didn't flag functions whose only problem is the `cache` instruction
  (80008450, 80008494: N64Recomp stopped with "Unhandled instruction: cache"). It does now.
- SamSho's widescreen wrap (`renamed`, func_800C709C) is gone.

**Build**: N64Recomp translates all 1271 functions with no warnings; everything compiles; `main.cpp`
calls `func_80008000`.

**First boot** (headless, Japanese BIOS, `--nvram` = a copy of `default_nvram_usa`):
`fatfurwa.exe --headless --no-sound --frames 3000 --nvram test_nvram.bin --dump-dir frames_boot --dump-every 150`
runs to the end with no errors. The pictures show the HNG64 logo, the region warning, the SNK logo
over the city, and the attract intro in 3D (the helicopter, Geese and his men, Terry). Interrupts
seen: level 0 (vblank), 3 and 17. The I/O board MCU and the sound board are being talked to.

Not checked yet: anything against MAME, the bottom of the picture (the game shows 432 lines, the
runtime 448), sound, the window build, and the raster interrupt. The menu art finds nothing (it still
looks for SamSho's table), as expected.

The save memory starts with "FATAL_FURY_WILD_AMBITION_v1.0A" at 0x2000 (byte-swapped in 16-bit
words), not SamSho's "BACKUP M", so the copied operator-settings code (`hw_game_options_ready`) stays
off and writes nothing. That is the right state until its table is redone for this game.

## 2026-11-26: title, coin-up and a first fight

Headless, USA BIOS (`--bios bios_us.bin`), `--nvram` = a copy of `default_nvram_usa`:

    fatfurwa.exe --headless --no-sound --bios bios_us.bin --frames 7800 --nvram test_nvram.bin
        --dump-dir frames_fight --dump-every 90 --input-script "3100=coin1;3106=;3500=p1start;3515=;3700=p1b1;3706="

- **Region**: the USA BIOS gives the US "Parental advisory" warning and "(c) SNK Corp. of America 1998"
  on the title, so the region comes through.
- **Title** at about frame 3100. A coin there counts (CREDIT 1). **Start pressed at 3200-3300 is
  ignored** (the title is fading into the "How to play" demo); at 3500, during the demo, it works.
  Worth checking against MAME whether the real game also ignores it then.
- **"How to play"** demo: its captions are in **Japanese** even with the USA BIOS and USA save memory.
  Check in MAME whether the US version does the same, or whether a language byte isn't being read.
- **Select Player** with its countdown, the CPU picks the opponent (Joe), world map, "1st stage" card,
  VS screen, "Round 1 / Fight", and a whole fight against the CPU on the sunset stage: health bars,
  timer, the 1P/CPU tags, hit counter, special-move effects, knock-down. No errors, no unknown calls.
- **The floor is missing.** Below the shoreline the picture is black: the fighters stand on nothing.
  This is the tilemap the game switches on part-way down the screen with the raster interrupt (irq
  level 1), which the runtime doesn't generate (MAME `hng64.cpp` ~2193, `hng64_v.cpp` ~645). Only
  irq levels 0, 3 and 17 were delivered. **This is the next job.**
- The picture's bottom 16 lines (448 vs the game's 432) look plain here; not checked closely yet.

## 2026-11-26: the floor (raster interrupt)

**What the game does.** Once a frame `func_8000E380` reads a word at 0x800E3EA8. If it is non-zero it
writes 0x70 to sysreg 0x101C, then its low byte and its high byte to sysreg 0x100C (the raster line;
MAME keeps the two writes as two halves and uses the first), and clears bit 1 of sysreg 0x106C. If it is
zero it sets bit 1 of 0x106C instead. Then it writes the tilemap registers for the top of the screen
(through 0xC019000A/C, the TLB-mapped video registers, from a table at 0x800A1DAC). The level-1 handler
0x80039F84 acknowledges the interrupt and calls the routine whose address is at 0x800E3EA0, which
switches the tilemaps over for the floor.

**MAME** (`hng64.cpp` `hng64_irq`, `vregs_w`): 264 line-pairs per frame, 224 visible (the 448 picture
rows), vblank at 224. Interrupt level 1 comes at line-pair `pos[0] + 8` if that is below 224. A write
that changes a video register first draws the screen up to the current row (`update_partial`), so the
rows above the split keep the old registers.

**Here:**
- `hw.cpp`: writes to 0x100C fill `g_raster_pos[2]` in turn; `schedule_raster()` works out the tick
  (frame start + (40 + pos + 8) / 264 of a frame) when a write comes and at each vblank; a line already
  passed waits for the next frame. When it is due, and bit 1 of 0x106C is clear, `hw_events` tells the
  picture (`video_raster_split(2 * (pos + 8))`) and raises level 1. MAME doesn't model the 0x106C bit;
  the game obviously means it as "no raster interrupt", so it is honoured. The raster state is in the
  save state (`hw_state`), so rollback keeps it.
- `video.cpp`: `video_raster_split` keeps a copy of the video registers (`g_regs_top`) and the row.
  `run_split_lines` draws the back and front tilemap lines above the row with the copy and the rest with
  the live registers (the pointer is swapped between the two line runs, never during one). The split is
  forgotten after each drawn frame.

**Result** (headless, USA BIOS, 9600 frames): the floor is drawn and joins the background cleanly (the
snow stage, Terry against Andy). Level 1 was delivered 6314 times in 7800 frames. The whole loop still
works: intro, title, how to play, select, VS, a fight with the floor, "Excellent", "Winner", the continue
countdown, game over and back to the boot screens. No errors.

The CPU's choice of opponent changed from the earlier run (Joe on the sunset stage before, Andy on the
snow stage now): the game's random numbers come from the cycle counter, so any change in timing changes
them. Not a problem; worth knowing when comparing runs.

## 2026-11-26: save memory, picture, frame rate, first window run

**Save memory at power-on.** `hw_init` now fills the nvram from `default_nvram_<region>` (Japan for
brom1, USA for bios_us, others for bios_export, Korea for bios_korea), as MAME does; a saved `nvram.bin`
replaces it afterwards (`fe_nvram_init`). Headless runs get it too. **The files are MAME's memory on a
little-endian PC: each 32-bit word is little-endian.** The earlier test runs fed `default_nvram_usa` in
with `--nvram`, which reads big-endian: the game found a bad signature and set its save memory up again
with its settings zeroed (it writes the same "FATAL_FURY_WILD_ANBITION v_0.01A" signature itself, so it
does set up the signature, just not the operator settings). Those runs had the wrong settings; with the
right ones the title also shows "PRESS 1P START BUTTON". (`nvram.bin` itself stays big-endian, as before.)

**Picture.** The game draws into the board's 512x448 picture as MAME does, but only rows 16-447 are
shown (tcram 0x04 = `0000 0010`: the shown area starts 16 lines down; 0x08 = `0200 01B0`: 512x432).
`product.h` has `PICTURE_TOP` 16 and `PICTURE_H` 432. `VIDEO_H` stays 448 (the internal picture); the
window (`fe_present_frame`), the frame dumps (`save_bmp`) and the enhanced renderer use the shown rows:
`hd3d.cpp` samples the 2D layers at rows `pic_y0 + uv * pic_ys` and spreads the 3D buffer over the shown
rows (MAME: 3D row = (line - top) * 512 / height). The window size, the whole-number scaling, the
scanline filter and the CRT shader use `PICTURE_H`. `update_visarea` prints a line if the game ever asks
for other rows (it didn't in 6100 frames). A first try made the internal picture 432 high, which kept 16
empty rows at the top and cut the credits line off the bottom.

The 3D window the game sets is ±256 x ±224 (448 units) for full-screen scenes, plus a centred ±256 x
±144 one every other packet. The `448` in `video3d.cpp` is that unit, not the picture height, and stays.

**Frame rate.** Kept at 59.43 Hz, not MAME's 61.651673 ("not verified", `hng64_v.cpp`, on the idea that a
shorter picture is a faster frame). The timing register tcram 0x00 = `0007 00E4` is the same as Beast
Busters 2nd Nightmare's (448 lines, 59.43 Hz); only the shown part differs, so the frame should take as
long. The game's fight clock counts 60 frames a second (720 frames = 12.00 s on screen). All the copies
of the rate are now one setting, `FRAME_HZ` / `FRAME_HZ_TEXT` in `product.h` (I/O MCU and V53 cycles per
frame, netplay's frame time, the window's pacing, the menu's "Arcade speed" label).

**First window run** (`--no-throttle --frames 6200 --wav win.wav --shot-every 600`, USA region by default):
Direct3D 11 on the RTX 5070 Ti, the enhanced renderer starts, the floor shows in the enhanced picture too,
the 3D is sharp at the window's resolution. The sound board ran the whole time: 104 s of audio, levels
steady (rms ~300-1600, peaks up to ~19000, nothing clipped), 3744 key-ons. Nobody has listened to it yet.

## 2026-11-26: arcade options, controls, online wait point, menu art

**The Test menu** (F2; `tools/testmenu.py`): MAIN MENU = memory, monitor, I/O, sound tests, coin data,
GAME OPTIONS, SYSTEM OPTIONS, exit. On an option page **A cycles the value** (the stick only moves the
cursor), and **the game saves only when you leave through every EXIT** (the page's, then the main menu's).
`testmenu.py` needs those steps in its script, e.g. Difficulty:
`testmenu.py o_difficulty 5 a d d d d d d d d d d d a 60 d d d d d d d a 300`. Its base file has to be made
from `default_nvram_japan` (word-swapped to big-endian), since a run that changes nothing writes no file.

**Arcade options** (one byte each, value = the game's own number):

| nvram | Test menu | values |
|---|---|---|
| 0x2020 | DIFFICULTY | 0 easy, 1 normal, 2 hard, 3 hardest |
| 0x2021 | TIME COUNT SPEED | 0 slow, 1 normal, 2 fast |
| 0x2022 | DAMAGE LEVEL (CPU) | 0 mini, 1 normal, 2 max |
| 0x2023 | DAMAGE LEVEL (VS) | same |
| 0x2024 | MATCH COUNT (CPU) | 0 = 1 match ... 4 = 5 matches |
| 0x2025 | MATCH COUNT (VS) | same |
| 0x2026 | EVENT MODE | 0 off, 1 on |
| 0x2027 | VIOLENCE | 0 off, 1 on |
| 0x2028 | LANGUAGE | 0 Japanese, 1 English (USA default: English) |
| 0x2029 | DEMO SOUND | 0 off, 1 on |
| 0x202A | FREEPLAY (SYSTEM OPTIONS > COIN/CREDIT SETTINGS) | 0 off, 1 on |

**The settings block has a checksum and a RAM copy.** 0x2000-0x2A57: the signature, the settings, and at
0x2A54 the XOR of the 0x295 32-bit words before it (checked against the saved files). The game works from a
copy in RAM at 0x800E1360: `func_8006565C` loads it at boot and checks the XOR (a mismatch calls
`func_8006457C`, which presumably starts the settings again); `func_800656E4` recomputes it and writes the
block back. So `hw_game_option_set` writes the byte into the RAM copy and the nvram, and recomputes the
checksum in both. Ready = both copies start with "FATAL_FURY_WILD_". (SamSho 64 had no copy and no checksum.)

**Menu pages.** Game: Free play, Region (warning screen, copyright line, starting settings; after a
restart), Language (Japanese / English: the game's own LANGUAGE byte). Rules: Difficulty, Timer speed,
Damage (1 player, versus), Rounds to win (1 player, versus), Event mode, Violence, Sound in the title
demo. SamSho's Continue, Credit counter and One coin for versus are gone (this game's Test menu has
none of them), and so is SamSho's "violence level 3 on first boot" (`fe_nvram.cpp`). Not yet tried from
the menu in a window, nor whether Language changes the text straight away or only after a restart.

**Controls.** The "How to play" demo: A punch, B kick, C strong attack, D + stick moves into the background
or the foreground. The Controls page and `controls.ini` say so. Standard layout: punch X, kick A, strong
attack Y, D on B and RB. The Neo Geo pad layout is unchanged.

**Online wait points.** `FATFURWA_LOGVBL=1`: every frame ends in the main loop's wait, `func_800746A8`, but
at a different stack depth per kind of screen: sp **0x80007F88** in fights (1800 of 1800 fight frames), and
0x80007F80, F70, F68, F60, F40 and EE0 on the attract, title, "How to play" and select screens. (SamSho's
0x80003F18 never matched, so no state could ever have been saved.) `tools/netplay_test.py` now coins up at
3100, starts at 3500 (player 2 at 3600-3660), and no longer sets SamSho's widescreen-culling variable.

With only the fight depth allowed, the test **failed** under a bad connection ("40,10,2": out of step at
frames 3360 / 3660, rollbacks up to 2897 frames deep): before the first fight there was nothing to roll back
to, and replays of thousands of frames across the coin-up drifted (the sound board stays out of rollback).
Over a perfect connection it was already in step (65 of 65 memory checks the same, host = ordinary run).
Now `netplay.cpp` allows a state at any of the depths in `WAIT_SPS`, keeps the depth with the state, and
puts one back only at the same `site` **and** the same depth (so the PC's own stack is the same). Build
string "ReFury netplay 2". Result, same bad connection: **PASS**, host fingerprint = the ordinary run's
(B4A3A5ACA8994449), 60 of 60 memory checks the same, deepest rollback 7 frames. Not yet tried between two
real PCs.

**Menu art: not found yet.** On the select screen the sprite list (`FATFURWA_SPRITES=4000`) has only the
small boxes and name plates; the big illustration must be a tilemap layer. `menu_art.cpp` now builds
nothing (`kRecipeKnown = false`) instead of reading SamSho's table, and says so once in the log. The menu
still takes a `menu_art.png` next to the exe. (Wrong: see the next section. Frame 4000 was already past
the select screen.)

## 2026-11-26: checks while the owner was away

All headless or scripted; no human play yet.

**`hw.cpp` leftovers.** The "SamSho debug-dip offsets" in the to-do list don't exist any more (nothing
reads SamSho's addresses in `hw.cpp`). tcram 0x48 (vblank status): Fatal Fury does read it (a temporary
log showed reads in and out of vblank); all ones during vblank is what MAME returns, so it stays, with the
comment saying so. The only SamSho RAM addresses left anywhere are in `video.cpp`'s `extract_who()`, used
only by the `FATFURWA_EXTRACT` art tool; marked there.

**Language from the menu**: works, and takes effect straight away. Game page > Language > Japanese wrote
nvram 0x2028 = 0 (and only that, with the checksum redone), and the attract mode's "How to play" captions
then came out in Japanese; the English run shows "A Button : Punch" etc. So the Japanese captions seen
earlier were the old, wrongly loaded save memory. (Note for scripted menu tests: rows that are switched
off, like "Restart now to apply", are skipped, and the row after the last one wraps to the first. The US
default really has FREEPLAY = 0.)

**Region with an existing save file**: booting the Japan BIOS (`brom1.bin`) with a save file made under
the US BIOS works: Japanese warning screen, the Japanese title logo, "SNK CORPORATION" copyright, and the
saved settings (English) are kept. The game doesn't mind the other region's bytes.

**Widescreen, as it stands**: in fights the background and floor already reach the sides (the tilemaps
are widened and the 3D arena too), but the health bars stay in the middle (the "health bars at the edges"
option looks for SamSho's HUD and does nothing here), and some arenas show a bad grid patch at the right
edge (Cosmic Bowling, top right, past x = 670 of 768): an unwritten part of a tilemap. The Widescreen page
now has only an "In progress" line and "Sides outside fights"; SamSho's rows (health bars, sword clash,
super move, ...) are out of the menu, their settings still parsed in `settings.cpp`. Picture shape's
help text says widescreen is in progress.

**Installer, end to end**: `make_package.py` (89 source files, 311 MB unpacked, 78 MB zipped; no game data
in it, checked by name), unzipped to a clean folder, `Setup.exe /rom= /bios= /dest= /silent /noshortcuts
/noregister` with PATH cut to Windows' own folders: unpacked the ROMs, translated, compiled 48 files with
28 jobs, linked, ran its own test and installed `ReFury.exe`. That exe and the developer build give the
same RAM fingerprint after 5000 frames of the scripted game (A2E8033754231F52). Setup still has no picture
or icon (`setup_art.png`, `icon_art.png` in the root, the owner's to supply).

**Menu art: the select-screen pictures are sprites after all.** At frame 3800 of the scripted run
(`nettest/host.txt`; select screen roughly 3650-3900) the sprite list holds each fighter's half-body
picture as two 256-colour blocks of sequential tiles, plus smaller ones on top:
- left (1P) at x 0: y 0x30 then y 0xB0; right at x 0x140: y 0x20 then y 0xB0 (sprite `pos` is y << 16 | x);
- `ctl` low byte = (columns - 1) << 4 | (rows - 1), e.g. C7 = 13 x 8, D9 = 14 x 10; each 256-colour tile takes
  two tile numbers, so the next block starts at tile + columns * rows * 2;
- seen: 0x872A (16x8) + 0x882A (16x10), palette bank 8 (the fighter under the cursor first, likely
  Terry); Andy 0x896A (13x8) + 0x8A3A (14x10), bank 8, tile word has 0x02000000 set (flipped, on the 1P
  side); Mai 0x8DC6 (11x9) + 0x8E8C (11x10), bank 0xE. Andy starts exactly where the 0x872A pair ends, so
  the pictures lie one after another in the sprite ROM.
- Smaller blocks drawn over them at the same time (0x0210BE3C / 0x0010C0C4, sizes 77/89 and 57/59) are
  probably the lower half or the arms.
- The 3D list on that screen is only the spinning globe.
(Found since: section "menu art".) Not found yet: the table giving each fighter's first tile and block sizes. The tile numbers are not in the
program ROM as 32-bit words, 16-bit words, halved or counted from 0x8000, and the size codes (F7 F9 C7 D9)
aren't stored as a run at any stride up to 32. The RAM copies at 0x800E66E0/0x800E86E0/0x800EA6E0 are the
game's three sprite list buffers; 0x800D8740 is just a counting table. Next step: find the code that
fills those buffers on the select screen (it gets the tile from somewhere: probably an animation-frame
record with a different layout) and the palettes (look the select screen's palette bank 8 / 0xE colours
up in the program ROM, as was done for ReSho 64).

## 2026-11-26: intro letterbox (where the 3D sits on the screen)

The owner saw in the intro that Geese's walking legs were cut off above the shins, with the background
showing where the top of his trousers should be. The same thing was on every letterboxed shot: the
helipad and the helicopter's rotor were cut off by a straight line too.

**Cause.** The intro draws its letterboxed shots with a second 3D window, +-144 lines
(`FATFURWA_LOG3D`: packet words 12-13 = 0090 / FF70), next to the full-screen one (+-224). The 2D black
bars leave picture lines 81-367 open (shown rows 65-351), which is that window placed on the board's
448-line picture (lines 80-367). The runtime followed MAME and spread the 512-line 3D buffer over the 432
*shown* lines, which put the 3D 8 lines low and 4% short. The window then began at shown row 77, so
rows 65-76 had the background and no 3D.

**Fix** (`video.cpp` `draw_3d_layer`, `hd3d.cpp` composite): the 3D buffer covers all 448 lines and the
top 16 are hidden like the 2D picture's (3D row = line * 512 / 448). This is a deviation from MAME. The
letterbox lining up exactly is the reason, together with the game's full-screen 3D window being +-224, i.e.
448 lines. Checked: the intro (feet, helipad, Geese and his men), the title, how to play, select and a
fight (Terry against Toji Sakata), in both the software and the enhanced picture. The bottom of the 3D is where
it was, and things higher up sit up to 16 lines higher and are 4% taller. Nothing looked wrong; worth a
look against footage of the real board.

## 2026-11-27: flickering line in the sky (enhanced picture only)

The owner saw a horizontal line of flickering orange, white and other colours across the sky in the city
shot with the SNK logo. It is only in the enhanced (Direct3D) picture, so the frame dumps (software
picture) never showed it; window screenshots (`--shot-every`) did, at shown row ~201.

**Cause.** The city skyline in that shot is 3D: tall textured panels (triangles 236-240 of 1139 at frame
999) whose texture starts exactly at s = 696/1024, right under another picture in the texture page. The
enhanced renderer draws with 4x anti-aliasing, and a pixel on a polygon's edge is shaded once at its
centre, which can lie just outside the polygon. There the texture coordinate came out a hair under 696,
so texel row 695 (the neighbour's colours) was drawn along the panels' top edge. Smoothing textures
wasn't the cause (it showed with smoothing off too). The software renderer shades only row centres
inside the polygon, so it never does this.

**Fix** (`hd3d.cpp`): the texture coordinates are interpolated at the centroid of the covered samples,
which cleared most frames. Rounding still put a few just outside, so each triangle also carries the span
of its corners' texture coordinates (`BOUNDS`) and every texture read, smoothed or not, is kept inside
it. Checked: no line in any of 176 window screenshots of the shot (every third frame), and the intro,
title, how to play, select and a fight look as before.

New diagnostics: `FATFURWA_HDTRI=a,b` draws only enhanced 3D triangles a to b-1 (and prints them when there
are 16 or fewer), which is how the panels were found by halving; `FATFURWA_3D_HOLES=1` paints magenta where
the software 3D layer has nothing.

## 2026-11-27: the flash at the cut to Geese's feet, and black lines on the floor

**The flash.** At the cut from Geese and his men to his feet the city flashed for 2-3 frames in wrong
colours (orange buildings, red shoes, blue floor). `FATFURWA_PALWATCH=2270,2290` (new: prints each palette
bank that changes, how far into the frame and in which function) and `FATFURWA_LOGVID` show what the game
does: it sends the new 3D scene during frame 2279; at the start of frames 2280, 2281 and 2282 it loads the
scene's palette banks 1, 2 and 4, one a frame; and from frame 2281 it fades the picture in from black with
the second fade register (tcram 0x1C = FFFFFF, 7F7F7F at 2285, 0 at 2286). Two things in the runtime broke it:
1. **The 3D never faded.** Like MAME, the 3D palette only used the first fade register (0x18), and this game
   does every fade to and from black with the second one (0x1C) and never uses 0x18 (checked over the
   intro, title, select and a fight). So the 3D city, floor and shoes stayed lit, in the half-loaded
   palettes, while the sky faded. (Every other fade in the game had the same fault: the 3D stayed lit.)
   MAME's own notes say 0x1C "fades on fatfurwa before buildings in intro"; its line for that is commented
   out. Now (`video.cpp` `set_single_palette_entry`) the 3D uses the register the first group of tilemap
   layers is set to (tcram 0x14 bit 16, as in `tilemap_clut`), which is set throughout this game.
2. **The 3D came a frame early.** The board has two 3D frame buffers (MAME: "framebuffer A0 / A1", and its
   vblank handler is labelled "rising edge and buffer swap" though it only clears), so the 3D drawn during
   a frame is shown from the next vblank. The runtime showed it straight away, as MAME does, so frame 2280
   had the new scene before the fade began. Now `video_frame` keeps the 3D finished at the vblank
   (`g_3d_shown`, and the enhanced picture's triangle snapshot) and shows it at the next one. The game's
   timing at the cut (fade and palettes one frame after the 3D) is what this expects. Not settled: whether
   the 2D floor and the 3D fighters were meant to line up with or without this delay (the floor scroll
   comes through the raster split registers, which the quick log didn't catch); nothing looked off in a fight.

Result: frames 2278-2280 Geese and his men, 2281-2284 black, the feet scene fades in at 2285-2286, in both
pictures.

**The black lines on the floor.** Behind Geese's feet, rows of the floor near the skyline were black across
the whole width, and jumped as the camera moved. Not gaps (`FATFURWA_3D_HOLES` shows none): the floor texture
is squeezed so much there that each screen row skips about 20 rows of texture (`FATFURWA_TEXPROBE=frame,x,row`,
new: prints the texel drawn at a pixel on rows row-4 to row+4), so a whole row of the screen could land on a
dark joint between the paving slabs. That is the arcade's own aliasing (it has no texture filtering) and
the software picture keeps it. The enhanced picture now averages a squeezed texture over the stretch the
pixel covers (`hd3d.cpp`: up to 16 texels in a grid along the pixel's footprint, from the screen-space
derivatives), so the joints show as the thin steady lines they are.

## 2026-11-27: widescreen

**Health bars at the edges.** `hud_shift_for` and `hud_on_screen` (`video.cpp`) still had SamSho 64's layout.
`FATFURWA_SPRITES=<frame>` now also prints each sprite block as drawn (`[blk]`: x and y range on the 512-wide
screen, group, tile word). This game's fight display is all priority group 1 (the credit counts group 0): TIME
and INSERT COIN, the health bars (frames 36-244 and 284-492), portraits, names, 1P / CPU plates and round
markers along the top (lines 28-120), the power gauges and CREDITS along the bottom (lines 372-438), the clock
in the middle (228-292). Now everything in the top band moves out to its side except what lies wholly in the
clock's zone (x 224-296), and the bottom band splits at the middle. The display counts as on screen when a block
150 or more wide sits in the top band on each side of the middle (the bars' frames). Result: bars, portraits,
names, markers and gauges at the screen edges, the clock in the middle, in every frame of a scripted match.

**The patch at the right edge** (Cosmic Bowling: a grid over the right side, covering the power gauge) was
tilemap layer 0 (`FATFURWA_HIDE_TM=1` removes it). `FATFURWA_TMINFO=<frame>` (new: where each layer reads its
tilemap at the margins and the arcade's edges, lines 100/200/400) shows layer 0 is the screen layer (settings
0860: no wrapping, 1024 wide, the arcade's 512 columns exactly its columns 0-511, not scrolled). The arcade
never shows its columns 512-1023 and the game leaves junk there; the widescreen sides read 512-711. Now a layer
pinned to the screen like that draws nothing in the sides (`tilemap_draw_roz_core_line`); a full-screen picture
on it is widened like any other that stops at the screen edges. The other arena layers (0FD1, 0FD6, 17DB) wrap
and scroll with the camera and reach the sides by themselves.

**The intro went wide.** It uses the same perspective floor layer as a fight, so it counted as an arena: the
3D filled the sides while the letterbox bars and the white flash stopped at the 4:3 edges (and the junk grid
showed on the right). Its 3D is drawn in the letterbox window (clip rows 91-421 of 512) and fights use the
whole one, so `wide_scene` (`hd3d.cpp`) now goes wide only with 3D drawn and all of it in the full window
(the sepia flashback has no 3D at all). The half second that a fight's last frames without 3D stay wide is
unchanged. Intro, title, attract demo (the DEMONSTRATION fights are wide) and win-rate screens checked.

**Also fixed on the way:**
- `prepare_wide_2d` (the full-screen picture check) drew each layer with the floor's registers only; with the
  raster split the rows above it now use the interrupt's registers, as on screen.
- The one-sided picture check skipped SamSho 64's scenery layers by their settings (0FFA, 0FFF, 0F55, 0F4D),
  numbers that mean nothing here; now it skips layers that wrap (this game's arena scenery).

**Widescreen page**: Health bars (Arcade position / Screen edges), Full-screen pictures (Arcade 4:3 /
Stretched / Edges stretched: one row for all, as no kinds of this game's own were found; the K.O. and FIGHT
banners are sprites and already reach across), Sides outside fights. **Menu help text** now breaks onto a
second line when it's wider than the panel (several rows ran past the edge: Picture shape, Region, ...).

Not checked: the other arenas in a real fight (only Cosmic Bowling, and the street in the attract demo), the
Japanese BIOS's layout of the fight display, two players (the INSERT COIN side then shows player 2's display).

## 2026-11-27: menu art (the select screen's fighter pictures)

The pause menu now shows the fighters' half-body pictures from the select screen, built from the player's own
sprite ROMs at start-up like ReSho 64's (`menu_art.cpp`; `FATFURWA_DUMP_ART=<folder>` saves them as .bmp).

How they were found:
- `FATFURWA_MEMWATCH=a,b,ADDR` (new, `hw.cpp`: each change of a 32-bit RAM word during frames a-b, with the
  function) on the sprite list's tile word, then a temporary trace of every write of the tile number (not
  kept: it has to go into the memory writes of the translated code), showed `func_8006C2C4` building the
  sprite entry from a 16-byte **frame record**: { tile, rows - 1, columns - 1, anchor y, anchor x, 2, 0,
  picture }. The sprite's x is the object's x minus the anchor x (y likewise), and its tile is the record's
  plus 0x8000 (set when 0x800E3F02 is 0).
- The records for the select screen are in RAM at 0x80168AD0 (pictures 5-0x12; 6-0x11 are the fighters).
  They are not in the program ROM as they stand (searched in every byte order), so the game unpacks them; the
  numbers are written out in `menu_art.cpp` and checked against the ROMs at start-up.
- Where the blocks go: walking the select cursor over every fighter (`p1right`; the bottom row is reached
  with right + down, as it sits offset) and logging the blocks (`FATFURWA_SPRITES`, `[blk]` lines) shows that
  each fighter's two big blocks share one anchor, 160 lines apart, and the three small third pieces (Joe's
  headband, Geese's sleeve, Billy's staff) sit at a fixed place from it.
- Colours: `FATFURWA_PALBANK=<hex>` (new) picks the palette bank `FATFURWA_SPRITES` prints; bank 8 on the
  select screen holds the fighter under the cursor, found in the program ROM at **0xF46A18 + (picture - 6) *
  0x400** (256 words 0x00RRGGBB).

Pictures: 06 Terry, 07 Andy, 08 Joe, 09 Mai, 0A Geese (selectable after Billy on this version), 0B Kim,
0C Billy, 0D Yamazaki, 0E Raiden, 0F Toji, 11 Tsugumi; all 11 checked by eye. 10 is **Li Xiangfei**, the
hidden fighter: in the menu too since the unlock option (next section).

## 2026-11-27: against MAME

MAME 0.287 (the owner's, in Downloads) run without a window, with a Lua start-up script taking snapshots on
chosen frames (`-video none -nothrottle -skip_gameinfo -autoboot_script`; its `fatfurwa.zip` lacks
`default_nvram_others`, so `-rompath` also names this project's `roms`). Compared with ReFury's frame dumps
(`--headless --dump-every 1`) by finding the best-matching frame for each snapshot.

- **Start-up.** MAME's default run shows no WARNING screen; with `-bios japan` it shows the same one as
  ReFury's headless run (Japan BIOS), so the region decides that, not the emulation. Same region: ReFury is
  about 50-60 frames ahead, because it starts the game straight away and skips the BIOS's blue ROM-check
  screen (MAME frames 10-80), as the other recomps do. After that the offset stays constant.
- **2D.** Frames with only 2D (the sepia flashback, the SNK logo over black) are identical to MAME's, pixel
  for pixel, once lined up.
- **3D timing.** The 3D matches MAME's one frame later: the double-buffered 3D (section "the flash at the
  cut"), on purpose.
- **3D framing in the letterboxed intro.** MAME's picture inside the +-144 window is 1.56 times taller
  (448 / 288): it spreads the small window over the whole screen height and cuts it to the window, so
  everyone is stretched tall. ReFury treats the window as a viewport at the normal scale (the reading that
  real-board footage confirmed for Buriki's how-to-play window), so proportions are kept and the letterbox
  edges still line up exactly. Left as it is; worth a look against footage of the real board's intro.
- Horizontal placement and the letterbox rows (65-416 of the shown picture) are the same in both.

## 2026-11-27: Li Xiangfei (Game > Unlock Li Xiangfei)

**Where the roster is decided.** Walking the select cursor showed Geese in a hidden box: right from Billy (the
last of the bottom row's four) goes to Geese, and right again back to Yamazaki; left from Yamazaki goes to
Billy. A RAM search over the walk found the cursor's slot at 0x80089912 (Yamazaki 6, Billy 9, Geese 10); a
temporary trace of writes to it (not kept) led to the cursor code, `func_8003D8A8`. It reads a signed byte at
**0x800E1DD2** to decide how far the bottom row goes: 2 = slots 6-9 only, 1 or 3 = slot 10 (Geese) too,
0 (and 4 or more) = slots 10 and 11. That byte is loaded from the settings (RAM copy 0x800E1392, save memory
0x2032; factory value 3, set by the game's resets at 0x800643A0 / 0x80064694 / 0x80064C14) and read in about
40 places. The game itself sets 0 at the start of a game when the halfword at gp-0x79F6 is set (not looked
into). The fighter numbers in that code are picture - 5 (Terry 1 ... Xiangfei 11, Tsugumi 12).

**With 0** the bottom row shows six boxes: Xiangfei at the left, then Yamazaki, Tsugumi, Toji, Billy and Geese.
Checked: picking Xiangfei gives her select picture ("XIANGFEI"), the versus screen and a fight against Toji
Sakata ("LI XIANGFEI" on the health bar) that plays.

**The option** (`hw.cpp`, on by default like ReBuriki's "Unlock Silber"): at every vblank the working byte is
set to 0. The one function that copies the working settings into the saved copy, `func_800641C4` (called when
the Test menu saves), is wrapped (`fatfurwa.toml` `renamed`, `kernel.cpp`): while it runs the byte holds the
saved value, so the unlock never reaches the save memory. Checked: a Test-menu change of Difficulty saved with
the option on and off gives byte-for-byte the same save memory (0x2032 = 3 both times). Turning it off puts the
saved value back. Headless runs leave it off unless `--set unlock_xiangfei=1`; with it off the scripted
5000-frame run still ends with fingerprint A2E8033754231F52. Online the host's setting goes to the joiner in
the start-up handshake (build string "ReFury netplay 3"); the bad-connection test passes (60 of 60 memory
checks the same, host = ordinary run). Not tried online with the option on, nor between two real PCs.

Her menu picture (picture 0x10) is in the menu art now: 12 pictures.

## 2026-11-27: regions and violence

**Every region boots and plays.** Headless with each BIOS (`brom1` Japan, `bios_us`, `bios_export`,
`bios_korea`), the scripted coin-up and a fight, no save memory: all reach the fight; each starts from its own
default save memory (`default_nvram_japan`, `_usa`, `_others`, `_korea`).

**Violence.** The game reads the BIOS region into 0x800E3EFA (Japan 1, USA 2, Korea 3, Export 4) and, at each
coin-up (`func_80064020`), copies its saved settings into working bytes: VIOLENCE (save memory 0x2027) into
0x800E1DC7, LANGUAGE (0x2028) into 0x800E1DC8. **In Korea it then forces violence off and English**,
whatever the settings. The factory settings have VIOLENCE on in Japan and USA and off in Export and Korea.
What it changes isn't one picture (this game has no blood): forcing the working byte off from the select
screen on makes the same scripted fight go differently from the first exchange of hits.

Defaults now: region USA (English, violence on), as before; and a new install's save memory has VIOLENCE
switched on in every region (`fe_nvram.cpp`, `hw_game_option_set_saved`: save memory and checksum, before the
game boots). Checked: a first start with the Export BIOS ends with violence on in the save memory and in the
game. Korea still forces it off: that is the game's own rule for that region, left as it is.

**Floor split against MAME.** MAME's attract demo (Japan BIOS) shows a different fight from ReFury's headless
one (Mai and Joe at the waterfall against a street fight), because MAME uses the real clock and the headless
run a fixed one, so no frame lines up. Neither shows a seam.

## 2026-11-27: widescreen in every arena, and the K.O.

Two-player fights in a widescreen window (a scratch driver: both coin up, player 1 starts and skips the
how-to-play with A, player 2 joins, player 2's cursor is moved to each fighter, both pick, then random
controls; the arena is player 2's). Player 2's cursor starts on Andy; the bottom row is reached with left +
down (Billy), then right. All 12 arenas: Andy's night forest, Terry's street, Joe's river at sunset, Raiden's
canyon, Kim's market, Mai's waterfall, Billy's bridge, Geese's dojo, Yamazaki's alley, Tsugumi's Cosmic
Bowling, Toji's snowy shipwreck, Xiangfei's Chinatown (with the unlock). The two widescreen strips of every
third screenshot of each fight, tiled side by side: no junk at the sides anywhere; the straight edges seen in
the canyon, market and waterfall strips are the scenery's own (checked full size).

**The K.O. dropped to 4:3.** For about 80 frames after a K.O. the game shows a close-up looking up from the
floor, with the perspective floor layer off, so the frame didn't count as an arena (`FATFURWA_WIDE_WHY=a,b`,
new in `hd3d.cpp`: why a frame isn't shown wide). Now a frame with the health bars on screen (`hud_on_screen`)
counts as one too, and the K.O. stays wide with the bars at the edges.

The moments of a round's start, in widescreen (`--shot-frames LIST`, new: window pictures on chosen frames):
the VS screen wipes to the arena through its letters (4:3 backdrop, a few frames), the ROUND banner streak
slides in from beyond the left edge, ROUND 1, the red flash before FIGHT (whole width), FIGHT. None of the
fight's full-screen 2D was found cut at the old edges. The CREDITS counts stay at the 4:3 places until the
health bars appear, then move out with them (left as it is).

## 2026-11-28: leaving the operator menu

ReSho 64 found that EXIT on its Test menu's main page jumps to the BIOS start (0xBFC00000, a power-on
reset), which the recomp didn't have, so it stopped with "indirect call to BFC00000" (fixed there in
`get_function`). ReBuriki has reports of a black screen with the sound still playing after leaving the menu.

**This game doesn't do that.** EXIT on the main page goes back to the game's own start-up inside the
running program: the HYPER NEOGEO 64 logo within about 100 frames, the warning screen, the attract demo. No
jump to the BIOS, no restart of the sound board (no second "cpu OFF" in the log), nothing new for the recomp
to handle. The game code never jumps into the BIOS start at all: the only uses of 0xBFC0xxxx are reads of the
BIOS's region bytes (`func_80039914`, 0xBFC04000/1). So `stubs.cpp` is unchanged.

Checked headless, no window:
- `tools/testmenu.py exit 7 300` (Test at 1500, seven downs to EXIT, A at frame 1890): exit 0, the save
  memory as before, and the pictures go menu, black, logo, warning.
- The same menu steps followed by the 5000-frame fingerprint script moved 1900 frames later, 7000 frames, Japan
  and USA BIOS: back through the logo and warning (USA's parental advisory) to the attract demo, coin-up, the
  select screen and a full fight (Andy vs. Tsugumi in Cosmic Bowling). No error, no hang.
- Leaving through a page's EXIT and then the main menu's (how the Test menu saves; e.g. the `o_difficulty`
  runs earlier) takes this same way back.
- The clean-boot fingerprint is still A2E8033754231F52.

Not tried with a window (the pause menu's "Arcade operator menu" only simulates the Test button, and the front
end keeps no state about it, so nothing there waits for a reset).

## 2026-11-30: the select screen in widescreen, and white flashes

Found by the owner's first play test, both in a widescreen window.

**The select screen counted as a fight.** The K.O. fix (2026-11-27) made any frame with the fight display on
screen an arena scene, and `hud_on_screen` took a block at least 150 wide in the top band on each side as
the health bars. The select screen's fighter pictures are blocks like that (208-256 wide, 128-160 tall, top
at 48), so the select screen went "wide": the 3D grid behind it filled the wide picture while the 2D stayed
4:3, and the bottom corners (the player boxes, CREDITS) were pushed out to the screen edges. The bars'
frames are 208 x 32 (`FATFURWA_SPRITES`, fight frame 4900: two blocks of 13 x 2 tiles at y 40), so a block
now has to be at most 64 tall too. The select screen is back to a clean 4:3; fights still go wide with the
bars at the edges. (`FATFURWA_HUDWHY=1` lists the wide blocks the check looks at.)

**White flashes.** Every full-screen flash is the "add" palette modifier (tcram 0x24 slot 0, 0x28 = bank 0
+ an RGB amount) rising to white and falling back: the boot logo (208-236), pressing start (3505-3548), the
select screen's (3685, 3734, 3776), the white-out into the stage (3882-3916) and the fighters' intro after it
in the scripted run (`FATFURWA_FADELOG=1` prints the registers per frame; the fade registers 0x18 / 0x1C stay
at zero). What turns white is one 8-pixel tile of the front layer (layer 0, regs 08E0, not wrapping), blown up
over the whole screen: tilemap columns 504-511 across the 512 screen columns (`FATFURWA_HIDE_TM=1` makes the
flash go away; `FATFURWA_TMINFO`).

- First try (same day, undone): on 4:3 screens, clear the black widescreen sides to the colour the modifier
  gives black. The owner's play test: a flash going wide on a screen that is plainly 4:3 looks wrong.
- The real fault was in the wide screens: in the sides the blown-up layer read the tiles next to its one, empty
  on the left and filled on the right, so on the fighters' intro (3908-3913) the flash stopped at the old left
  edge and the how-to-play fade-in had a dark strip on the left. Now a layer blown up 16 times or more across
  (no wrapping, `incxx` <= 0x1000) reads its edge columns' pixels in the sides (`blown_up`,
  `tilemap_draw_roz_core_line`). So a flash fills a wide screen edge to edge and stays inside a 4:3 one.

Checked with pictures every 2-4 frames in a widescreen window: the whole attract intro, the scripted run to the
first round, and two 16000-frame two-player fights (Terry vs. Terry and Terry vs. Andy, random buttons: ROUND,
FIGHT, a time-out, a K.O., WINNER, the next stage's intro). `D:/tmp/edge_scan.py`-style check (a frame with
lit sides where most rows step by more than 45 at the old 4:3 edge): it flags the old build's 3910 and 3913,
and nothing in the new one.

**The intro's letterbox bars.** At the end of the Terry close-up (frames 3725-3782) the letterbox bars are two
sprites, each one 16x16 tile blown up 32 times across (sprite 0 at y -34, sprite 1 at y 402), fading from black
to grey. The demo fight's arena is already switched on behind the close-up's white 3D backdrop, so the frame
counted as an arena and went wide: white to the screen edges, the bars only in the middle, then back to 4:3
for the title. Now (1) a sprite that is one tile blown up 16 times or more across over the whole 512 columns is
drawn over the wide width too, and (2) a frame with such bars at both the top and the bottom
(`letterbox_bars`) is not an arena. `FATFURWA_LETTERBOX=1` logs the frames: 784-3782 of the attract intro,
none in either 16000-frame fight. The intro is now 4:3 from the first letterboxed shot to the title.

Checked: fingerprint A2E8033754231F52; the edge scan of fight 1 again: nothing.
**Online test:** `netplay_test.py --sim "40,10,2"` failed three times (host and joiner killed at the time
limit, their logs empty as stderr is fully buffered on Windows), but the same three copies started by hand
(offline, host, joiner) all finished: host fingerprint 09991FD3CEC763E1 = the offline copy's, memory the
same 60 of 60. With `--no-solo` the pair finished in 95 s. So the game is fine and something in how the test
starts its copies is not; not looked into yet.

## 2026-11-30: step buttons (Controls > Show > Step buttons)

This game has one button for the sidestep: D with the stick up or down (the "How to play" demo). Checked in a
fight (input script, D + up / D + down pressed on the same frame at 5300): Terry rolls one way or the other and
the 3D arena turns with him. The owner asked for one button for each way, as a switch.

- Two more controls after the arcade's ten (`FB_STEP_BACK`, `FB_STEP_FRONT`; `FB_ARCADE` = 10 is what the game
  is given). With `settings.ini` `step_buttons = 1` (off by default), holding one gives the game D and up (or
  down), the stick's other vertical direction released. `fe_read_host` does it, so online play sends the arcade's
  own controls and needs nothing new.
- Defaults in both ready-made schemes: LB into the background, LT into the foreground (both free); no keyboard
  keys. `controls.ini`: `p1_step_back_key / _pad`, `p1_step_front_key / _pad`.
- The Controls page's "Show" has a third group, "Step buttons": the switch, and the two controls when it is on.
- `FATFURWA_TEST_HOLD` names may now have an underscore (it read "step_back" as "step").

Checked headless through the player's bindings (`FATFURWA_TEST_HOLD`, coin, start, pick, then the step at 5300,
Terry vs. Toji): switch off = nothing happens, as with nothing pressed; on = the roll into the background or
the foreground. The menu page pictured. Fingerprint A2E8033754231F52. Not tried with a real controller.

## 2026-11-30: the game's icon (Terry)

The owner asked for Terry (his cap) as the icon. Nothing from the ROMs can be shipped, so, as ReSho 64 does with
its title logo, Setup makes it on the player's PC: after the new game passes its start-up test,
`build_from_rom.py` (`make_rom_icon`) runs it once more, headless for 2 frames, with `FATFURWA_DUMP_ART` set,
which saves the 12 select-screen pictures `menu_art.cpp` builds from the sprite ROMs. `tools/install/rom_art.py`
(plain Python: Setup's Python has no imaging library) takes Terry's (`picture_06.bmp`, 254x284), cuts the
128-pixel square at x 80, y -4 (his head and cap), lays it on a dark tile with rounded corners, makes 256 / 48 /
32 / 24 / 16 pixel PNGs and writes `rom_icon.ico`; the game is linked again with it. It checks the square's top
third is largely the cap's red and white, and any failure only means the plain icon. `make_package.py` ships
`rom_art.py`. Tried with a full `build_from_rom.py` install into a scratch folder: "icon: made from Terry's
select-screen picture", and the installed ReFury.exe shows it.

Setup.exe's own icon (shown before any ROM is chosen) is still the plain tile: it can't come from the player's
ROMs, and shipping game art in it is the owner's call (ReSho 64 does ship its logo there).

## 2026-11-30: online test failure = a real desync (fixed 2026-12-01)

`netplay_test.py --sim "40,10,2"` fails because the two online copies go OUT OF STEP at frame 3660 (player 2 coins
up at 3600 and presses start at 3660 in the test), then never settle, so they hit the time limit. It depends on
timing: started by hand the same three copies passed (60 of 60 checks), the test's way they fail every time
lately. New: `FATFURWA_NET_PROGRESS=1` (the test sets it) prints a progress line every 600 frames, written out at
once. Scratch driver `D:/tmp/nd/drive.py` (the test's three copies, each with `FATFURWA_RAMDUMP` into its own
folder): host = offline copy at 3600-3720; host and joiner differ from 3630 in a few bytes: 0x80007E58-5F,
0x80007DEF (stack area), 0x80089DE0-E3, 0x800A69AD/B5/BD/D9, 0x800E1248-61; by 4200 thousands of bytes. The
joiner's dumps are taken on its first pass (may be predicted frames before a rollback). Next: which of these
the joiner gets wrong and why a rollback doesn't put it right (state outside RAM? sound board replies?).

Later the same night:
- **Fixed 1: the sound board is now part of online rollbacks** (`savestate_set_without_sound(false)` in
  `netplay_start`; it runs in replays and their audio is dropped in `sound_frame`; `savestate_skip_sound` only
  with the old option). This game's sound-sending routine `func_8000A2D8` reads the board's status (0x68000006:
  0x18 busy, 0x80 ready, 0x400) and holds a sound back when it looks busy, and `func_8000A3A0` keeps its reply,
  so the board's answers are part of the game (unlike ReBuriki's). `FATFURWA_LOGRD=1` logs those reads.
  Replays cost more (about 4.3-4.8 ms a frame instead of under 1; longest rollback seen 45 ms).
- **Fixed 2: no guessing across a screen change.** A rollback can only go back to a state saved at the same code
  site and stack depth, and each screen waits at its own. The "play on with a guess" test accepted a state from
  any site, so after a screen change the game guessed, found the guess wrong and could never roll back: the
  test sat at frame 5000 with a wrong guess from 3952 for minutes (the time-outs). Now it needs a state this
  boundary can use; otherwise it waits for the real controls (a short pause at screen changes).
- With both: every run finishes in 95 s; 1 of 3 runs passed outright, 2 still went out of step from 3640-3660:
  the joiner's random seed 0x80089DE0 (stepped by `func_800746A8`, which the main loop calls while it waits for
  the frame to end) and stack bytes 0x80007E58-5F. Offline replays there are exact (`FATFURWA_SAVETEST=3602,4`
  and `3652,6`: identical; others can't load as the frames end at another code site, same stack). So what is
  left is online-only, around player 2's coin and start: next, how the controls / coin pulses are given to a
  replayed frame.
- `FATFURWA_NET_PROGRESS` also prints a line every 5 s of a long wait (what it is waiting for).

2026-12-01, continued:
- `FATFURWA_NET_CHECK_EVERY=1` (memory compared every frame) and `FATFURWA_NET_DUMP=dir:a-b` (each settled
  frame's first 1 MB of RAM) found the first differing frame exactly: 3628 identical up to 3627, right after
  player 1's b3+up at 3627 that the joiner had guessed wrong and rolled back.
- `FATFURWA_CHAIN=a,b` (hw.cpp) prints each frame's end: code site, sp and a hash of the native call chain
  (`RtlCaptureStackBackTrace`). Frames end alternately at two sites (one in each of two functions) everywhere,
  fights included; the main loop keeps a phase counter on the game's stack and reaches the waiting function
  from different places. **Same site and sp is not the same native call chain**, and a state can only be put
  back under the chain it was saved in (the native stack carries on). **Fixed 3:** slots are matched by site
  XOR the chain hash (`netplay_frame`). In fights the chains are just the two sites' (one each); on menus and
  screen changes there are dozens.
- **Fixed 4:** `save_slot` keeps the newest usable slot for every place (site + chain), not one of any place;
  falls back to the oldest if all 12 are kept.
- Offline fingerprints unchanged (A2E8033754231F52, merged script 09991FD3CEC763E1).
- **Fixed 5 (the cure, same night): rollbacks bring their own native stack.** `save_slot` now also takes the
  CPU's registers (`RtlCaptureContext`) and copies the native stack from there up to `run_game`'s frame (main.cpp:
  the game is started from a small `run_game`, which records where its part of the stack begins). `rollback`
  loads the machine as before, then switches to a 64 KB scratch stack, copies the saved native stack back in
  place and resumes with `RtlRestoreContext`: execution comes out of `save_slot` a second time, at the end of
  that frame, under its own chain of recompiled functions. So any saved state can be loaded from any frame end,
  and the site / chain matching (and the anchor's need for a same-place state) is gone. Saves are 0.3-0.4 ms
  with ~230 KB of machine state; replayed frames ~3-5 ms.
  Results: `netplay_test.py --sim 40,10,2` 3 of 3 PASS (83 of 83 checks, 85 s); `--sim 80,20,5 --seed 2` PASS;
  `--seed 3 --delay 1` PASS; `--sim 120,30,5 --seed 4 --frames 9000` PASS (149 of 149); `--seed 5 --frames 9000`
  PASS; `--windowed` (two real windows, drawing and sound) PASS, 168 rollbacks on the joiner. Offline
  fingerprint A2E8033754231F52 unchanged.
- (Superseded by Fixed 5) in 2 of 3 runs a guess made at 3791, in the middle of a screen transition where the chain
  shifts nearly every frame (3780-3792), is found wrong after the chain has settled into new ones: no slot at
  or before 3791 can be used from there, ever, so the copies stay out of step (and the test times out at the
  last frame). One run in three passes (34 of 34 checks with every-frame... no, 60-frame checks: PASS).
  The general cure is to make a rollback independent of the native call chain: save the native stack with
  each slot (from the current rsp to the base recorded in main) and put it back, switching to a scratch
  stack to copy it and resuming with RtlRestoreContext. Then any slot can be loaded from any frame end.
  A lesser measure (no guessing while the chain is not in a steady state) would not cover a transition that
  starts inside the guessing window (a K.O. to the winner screen).
- ReSho 64 / ReBuriki share this design; whether they meet the same case depends on how many places their
  frames end at (Buriki's notes: one wait point in fights).

## 2026-12-01: Setup's colours

Setup (`setup_win32.c`) now uses warm dark browns and an orange accent taken from the owner's Terry artwork
(`setup_art.jpg`, 837x1200, official SNK art the owner supplied and chose to ship, as with ReBuriki's and
ReSho 64's), and the picture is cropped from its top. A title-screen picture can't be used: Setup shows its
picture before any ROM is chosen, so it can't come from the player's ROMs, and nothing from them is shipped.
Checked with `Setup.exe /shot=`.

## 2026-12-01: every ending, and Setup's picture flipped

**Setup:** `product.py` `SETUP_ART_MIRROR = True`: `make_package.py` flips the picture left-right, so Terry faces
the panel and the SNK logo (top right of the art) goes under the fade, which is now longer (`setup_win32.c`:
the picture reaches full strength at 68% of its width instead of 50%). Checked with `Setup.exe /shot=`.

**Health in RAM** (found by RAM dumps across a fight, then pokes): player 1 0x8009D468 and 0x8009D572 (two
halfwords, 368 at full), the CPU / player 2 0x8009F8DC and 0x8009F9E6 (the same layout 0x2474 further on);
0x80089F5C / F80 (P1) and 0x80089F5E / F82 (P2) are the bars' copies. Setting it to 0 empties the bar but
doesn't end the round: the K.O. is decided when a hit lands.

**Playthroughs** (`tools/playthrough.py`, silent, headless, USA BIOS, Xiangfei unlocked): all 12 fighters
through arcade mode in about 33,000-38,000 frames each: every stage, Geese Tower, the final fight with
Geese, the fighter's own ending, the full staff credits, Congratulations / GAME OVER, back to the attract
(the win-rate ranking screens included). No errors, no stops. Endings seen: Terry, Andy, Joe, Mai, Kim,
Raiden, Billy, Yamazaki, Toji, Tsugumi, Li Xiangfei and Geese.

## 2026-12-01: 0.1.1, the owner's controller layout and one-press rebinding

- **Standard** controller scheme is now the Neo Geo layout (A punch, B kick, X strong attack, Y D) with the
  step buttons on the bumpers (LB into the background, RB into the foreground), and the step buttons are on by
  default (`settings.cpp`). 0.1.0's Standard (X / A / Y, D on B and RB, steps on LB / LT) is kept as
  **Alternative** (`controls.ini`: `p1_scheme = alternative`; the old name `neogeo` is no longer read).
- **Rebinding** (`fe_menu_host.cpp`): one press replaces the control's buttons (`bind_set_pad`) or key and
  closes the box; LB held while pressing adds or takes off a second / third button (`bind_toggle_pad`); LB on
  its own, pressed and let go, becomes the button; Esc cancels; 8 s of nothing cancels. Before, every press
  added or took off a button and the box only closed after 8 s on a controller.
- **Widescreen page wording:** "Fight flashes" (was "Full-screen pictures", whose help still mentioned
  ReSho 64's `widescreen_art` folder, unused here), "Sides on 4:3 screens" (was "Sides outside fights"), and
  clearer help for all three.
- Fingerprint A2E8033754231F52 unchanged; the Controls page, the step buttons, the rebind box and the
  Widescreen page checked with `--menu-test` pictures.

## 2026-12-01: 0.1.2, widescreen stays wide through a fight's end

Checked silently with a new per-frame log (`FATFURWA_WIDE_LOG=file`, hd3d.cpp: "frame wide|4:3 triangles") on
four arcade runs (Kim, Andy, Tsugumi, Geese, to frame 27000). Short drops to 4:3 inside the action: the end of
win poses (13-43 frames), the K.O. camera after an EXCELLENT (14), white flashes at round starts and after fights
(10-13), a one-frame flicker before each NEXT ENEMY, and the first 12 frames of the challenger drop-in. Every one
was "no arena (floor layer)": `FATFURWA_ARENA_WHY=a,b` (new) shows the floor layer (L3 17DB) switched off
(171B) while the arena's other layers are still set up and lit (0FD1 / 0FD6, wrapping, bit 8).

- **Fight continuity** (`screen_update`): up to 240 frames after the last plainly-fight frame, a frame still counts
  as the arena while a layer with the wrap bit is set up and has colour. The NEXT ENEMY, globe and select screens
  set up layers that don't wrap (0E51, 0E56, 1E1B), and the fade to the select screen is black, so those still go
  4:3 at once. The challenger drop-in and its "CHALLENGER" card are now wide all through (it happens in the arena).
- **Opening out** (`hd_draw`): from 4:3 to wide the shown width grows over 10 frames, the picture centred in a
  viewport of that width; back to 4:3 is at once (what it goes to has junk at its sides). A white flash on a 4:3
  screen into a wide one now opens out (frame pictures 9836-9856 of the Andy run: white 4:3, then the stage intro
  growing to full width over 8 frames).
- After: no short drops in any of the four runs; the 4:3 stretches left are the attract and title, select,
  NEXT ENEMY + globe (259 frames), Geese Tower and the ending. Frame rate measured 58.8 per second in a paced
  window (59.43 within measuring error). Fingerprint A2E8033754231F52; netplay test PASS (83 of 83).
- The possible edge lines the scan flagged (6) are busy scenery at the picture's edge, checked by eye; the blue
  intro screen's line (fixed in 0.1.0) didn't show in any run.

## 2026-12-01: 0.1.4, most controllers (SDL2 + SDL_GameControllerDB)

A player report: a Mayflash Saturn adapter and a Retro-Bit Genesis pad weren't seen (the game read XInput only).
- `tools/install/sdl/`: `SDL2.dll` (SDL 2.30.10, `SDL2-2.30.10-win32-x64.zip` from
  github.com/libsdl-org/SDL/releases, release tag `release-2.30.10`, .git-hash 9c821dc2), `gamecontrollerdb.txt`
  (github.com/mdqinc/SDL_GameControllerDB at commit 9d63598d, 2026-11-14; 870 Windows lines, 586 taken in), and
  `README-SDL.txt`. Licences (both zlib) in `licenses/`. `make_package.py` ships the folder; `build_from_rom.py`
  (`install`) copies the dll and the list next to the game.
- `fe_input.cpp`, "SDL (most controllers)": SDL2 is loaded at run time (`LoadLibrary` of `SDL2.dll` next to the
  exe, the ~30 functions used declared by hand), so the build needs no SDL headers or libraries; without the dll
  it falls back to the old XInput code (`FATFURWA_NO_SDL=1` forces that). Every pad is read as an SDL game
  controller and its state copied into the same `PadRaw` (XInput button bits, sticks, triggers) as before, so
  bindings, schemes and the menu are unchanged. Hints: background events on; SDL's own event queue switched off
  (`SDL_GameControllerEventState(SDL_IGNORE)`), states read each frame after `SDL_GameControllerUpdate`.
- Pads SDL has no entry for wait (opened as plain joysticks) until a button or hat is pressed, then get a plain
  mapping (`b0-b3` A B X Y, `b4/b5` bumpers, `b6/b7` Back / Start, `b8/b9` sticks, `h0` the D-pad, `a0/a1` the
  stick) and become a player's controller. On this PC the Keychron K10 HE keyboard and its Keychron Link dongle
  each present a 16-button, 6-axis "gamepad" (type unknown, vid 3434): before this rule they took players 1 and 2.
- The menu shows each controller's own name (Controllers row, the "connected" message).
- Tested: SDL starts and reads the devices here (no real pad was plugged in at the time; the Keychron devices
  correctly wait); a Setup install puts both files next to the game and the installed game uses them; fingerprint
  A2E8033754231F52; netplay test PASS. Not tested: an actual Saturn / Genesis / PlayStation pad (none here).

## 2026-12-03: slow Enhanced mode on weak graphics (the Steam Deck report)

A Quiver review of ReSho 64 (same Enhanced renderer as here): "very slow on Steamdeck OLED" in Enhanced mode,
even with everything turned down. Reading the code found why turning it down didn't help:
- Every quality drew with 4x MSAA, and the smallest preset (Performance, 2x = 1024 lines) is more than the
  Deck's 800-line screen. Auto was just the window's resolution: the menu said it "steps down if it ever can't",
  but nothing measured anything.
- In Enhanced mode the 3D was still also drawn by the software rasteriser (video3d drawShaded) into the 512x512
  buffer, a picture nobody looked at.

Changes:
- **Low 1x** preset: 512 lines, no anti-aliasing. Stored as quality=6 (QUALITY_LOW) so older settings.ini files
  keep their choice; the menu lists it second (menu.cpp k_quality_order).
- **Auto really steps down** (hd3d.cpp auto_step_tick): D3D11 timestamp queries around the renderer's work (a
  ring of 4, read back without waiting). Every 2 s after a 1 s settle: card time over 12.5 ms, or over 8 ms with
  6+ of 120 frames late, steps down: 4x AA, 2x, none, 3/4 and 1/2 of the resolution (never below 512 lines).
  Without timestamps, 12+ late frames alone. Never steps back up while running (no see-saw); picking a preset
  and Auto again starts sharp. Out of video memory in Auto also steps down instead of giving up.
- **No software 3D while Enhanced draws the picture** (video3d_set_software, decided in video_frame). Headless
  runs, Original graphics, and a frame after Enhanced failed still draw it. Just after Enhanced is switched off
  (F9, or the menu) the picture shown has no software 3D yet, so that frame is still drawn by the
  high-resolution renderer (video_picture_has_3d, fe_d3d11). Checked: F9 in the intro, every frame around the
  switch whole.
- **Log lines** (fe_window.cpp): at start "system: Windows | Proton / Wine, processor, threads" (Wine found by
  ntdll's wine_get_version); every 10 s of play "[perf] fps, late frames, game ms, drawing ms, graphics card
  ms, Enhanced size / AA / quality / filter / shape". advapi32 added to both link lines (RegGetValueA).
- README: "The game runs slowly" and a new "Steam Deck and Linux" entry.

Tested: fingerprint A2E8033754231F52, netplay test PASS; windowed with FATFURWA_FORCE_WARP=1 (Windows' software
renderer as a stand-in for a weak card): Auto went from 4x to 2x after "the graphics card needed 21.9 ms a frame
(43 of 120 frames late)". Not tested on a Steam Deck.

**Graphics card changes straight away** (same day). The setting used to need Restart game. Now present() sees
the setting differ from the card Direct3D was started on and runs the lost-device path on purpose (fe_window.cpp
switch_gpu): d3d_shutdown, d3d_init on the chosen card; the renderers rebuild on the new device by themselves.
If that card fails, the previous one is started again and the setting goes back (with a message). Tests:
FATFURWA_GPU_AT="frame:card,..." sets the setting at displayed frames. Checked on this PC (RTX 5070 Ti and the
i7's UHD 770): 5070 Ti -> UHD 770 -> automatic -> UHD 770 mid-intro, picture whole after each; a switch costs one
pause of up to ~0.25 s.

### Parked: the PlayStation version (SLUS-01001)

The owner has the USA disc. Looked at on 2026-11-26 and set aside so the work stays on the arcade game:

- **Arranged soundtrack**: `XA/STGRMX0.XA` and `STGRMX1.XA`, 16 remixed stage tracks, stereo 37.8 kHz.
  The owner wants this added later, as an Audio-page choice (arcade / arranged). It would be read from the
  player's own disc at install time, and played in place of the arcade's songs by catching the game's
  "play song" commands to the sound board. (`STGORG.XA` is the arcade music at 18.9 kHz, worse than the
  arcade's own; `OTHER.XA` holds jingles.)
- **Videos** (`STR/`): two openings, a title intro, four story intros and 14 character endings, 320x180.
  Possible later, optional.
- **Duck King and Mr. Karate** (PS1 only; `MENU.BIN` has the 14-name table): not part of the arcade data.
  Adding them would mean converting PS1 models and animation and carrying their moves into the arcade
  engine. Whether the PS1's move data uses the same format as the arcade's decides the cost; worth
  checking once the port runs. Not planned for now.
- **2026-12-04, looked again (parked until the releases are out):** the owner wants first to compare Mr. Karate
  with the arcade's fighters, to judge the PS1 models. The disc packs almost everything in `GAME.DAT` (91 MB): a
  table of (sector, size) pairs at its start, 543 entries; fighter-sized entries are ~300-400 KB, often in pairs of
  equal size. `MENU.BIN` lists Mr.KARATE, DUCK KING and Mr. Karate's ending. DuckStation is installed at
  F:\NonSteam\PS1\duckstation-windows-x64-release. Plan given to the owner: (1) side-by-side pictures from DuckStation
  and ReFury (Terry vs Terry, Mr. Karate next to arcade fighters), 1-2 h; (2) pull the bare models out of GAME.DAT
  and draw them with shape counts, half a day to 2 days; (3) adding them to ReFury, weeks and uncertain.

## 2026-12-03: 0.1.6, save states in files (8 slots with pictures)

What the player gets: the menu's SAVES page (4 x 2 cards: picture, slot, date; A / Enter load, X / F5 save,
Y / Delete delete, a second press before replacing or deleting), F1 or Back + Y to open it from the game,
quick save F5 / Back + RB, quick load F8 / Back + LB, F6 / F7 or Back + D-pad left / right to choose the slot,
F4 / Back + LT to undo the last load (pressed again it puts the load back). Files in `saves\` next to the exe,
about 1.5 MB each; Uninstall keeps them unless the player chooses to delete their settings. Off in online play.
Design chosen by the owner on 2026-12-03 (D:\Recomp Shared\TRACKER.md, SAVE-SLOTS.md).

**The hard part: a state that works in the next run.** Online play's rollback states hold the native stack and
registers (the recompiled game is native code), and those hold addresses that only mean something in the run
that made them. Saves can't be limited to one "safe" place either: frames end at many different places in the
recompiled code (FATFURWA_SITES=file logs them: the top place covers only 1278 of 5000 frames). So
`runtime/savefile.cpp` saves the native stack from run_game's frame down plus the registers, and makes the
addresses in them valid again:
- the program is linked without ASLR (`-Wl,--disable-dynamicbase`, in build_recomp.ps1 and Setup's
  build_from_rom.py), so return addresses stay put;
- the machine's memory regions are put at fixed addresses from 0x10000000000 (pagestate.cpp `place`);
- the stack moves between runs: every 8-byte word of the saved stack and registers that points into the
  old stack (or, should Windows refuse the fixed addresses, the old program or memory regions) is moved by
  the same distance. Then the stack is copied into place from a scratch stack and RtlRestoreContext carries
  on in `capture()`, as a rollback does.
- The sound chip object is saved as raw bytes and held pointers to its sample ROM and RAM buffers (heap): on
  load it now keeps this run's buffers (L7A1045::keep_buffers). That was the one crash found.
- A file names the program it came from (a hash of its code): any rebuild or update makes older saves
  "Older version: can't load" (the stack holds return addresses into the old code). They show dimmed with
  their picture.

Tests (all identical to the uninterrupted run, RAM fingerprint A2E8033754231F52 at frame 5000): saves at 10
places from frame 500 to 4900, each loaded in a fresh run, normally, with the stack moved
(FATFURWA_STACK_SHIFT=n) and with the memory moved (FATFURWA_ARENA_SHIFT=n): 30 of 30. Loading backwards,
twice in a run, saving after a load; with sound on; the installed copy on F:. `FATFURWA_STATEFILE=save:N:path`
or `load:N:path` (several, `;`) does it at the end of frame N. Netplay test PASS. In the window
(--test-keys with F-key codes 70-77): quick save, slot change, quick load, undo, the SAVES page; screenshots
checked. Not tested on a real controller: the Back combinations, and the coin now going in when Back is let go
(only if nothing else was pressed with it; while Back is held the game doesn't see the D-pad, bumpers, LT, Y or
Start). Not built yet from the agreed design: the strip on Start for pads without Back or bumpers.

## 2026-12-03: 0.1.7, save state buttons can be changed

Controls > Show: Save states. Each of the six save state actions (quick save, quick load, previous / next
slot, undo load, SAVES page) has one key and a controller button on its own or held button + button; plus a
"Hold button" row (Back, Start, LS, RS) that moves every pair to another hold button (Start for pads without
Back). Kept in controls.ini (`quick_save_key = F5`, `quick_save_pad = back rb`, ...). Code: fe_input.cpp
(`ss_*` in Bindings, `bind_set_ss_pad`, `back_chords` now works for any hold button: while it's down the game
doesn't see it, its partner buttons, Start or Back; let go alone, the game gets a 3-frame press of it),
fe_menu_host.cpp (`ss_do`, pairs fire before lone buttons, the capture for SS actions: first button let go alone
= on its own, a second pressed while the first is held = the pair). Rules: a save state key can't be a player's
key and the other way round; two save state actions on the same buttons: the older loses them; a lone button the
game also uses gives a warning (the game stops seeing it). F1, F4-F8 are no longer reserved keys.
Hints (SAVES page, the "Loaded" pop-up) show the current buttons. Tested: the Controls rows (screenshot), a
quick save moved to P (P saved, F5 did nothing). Not tested: a real controller.

## 2026-12-03: 0.1.8, the new pause menu (design A)

The owner chose design A from mockups (work/mockups/menu/). A slanted strip in the game's colours down the left
(product.h MENU_STRIP / MENU_ACCENT / MENU_ACCENT2 / MENU_INK; ReFury red and gold) with a big italic PAUSE, the
game's name, and the sections listed with symbols (RESUME, SAVE STATES, PICTURE = Display + Widescreen, SOUND,
CONTROLS, GAME = Game + Rules, ONLINE, SYSTEM); LB / RB or Q / E change section, up / down the rows as before.
The chosen section's settings sit in a slanted panel on the right; button hints in a bar along the bottom.
A fighter from the game's own art (menu_art.cpp, a different one each time) sits inside the strip, drawn in the
strip's colours (dark parts darker, light parts lighter: mode 4 in fe_ui_d3d11.cpp's shader) and cut off at the
strip's slanted edge (owner, 2026-12-03: "if the portrait extends beyond the red area, it's cut off").
New drawing: uip_skew (parallelograms: the shape test runs in unslanted coordinates, so the shader needed no new
shape code), uip_art_toned, uip_art_faded; fonts UI_FONT_CAT / HUGE (italic) and ICON; the glyph atlas is 2048 x
2048 now. ui.h UI_PAGE_* follow the new sections (menu-test names: resume saves display audio controls game
online system; "widescreen" and "rules" still work). Not done: the live preview of the screen filter.

## 2026-12-04: 0.1.9, the menu in two steps, QUIT, Menu mouse

The owner found LB / RB for a list that runs down the screen unnatural, and asked for: choose a section with
the D-pad, A to go in (the list steps back, the page lights up), B to come back. Agreed design: D:\Recomp
Shared\TRACKER.md, section 3b (all the recomps copy it).
- Two steps (menu.cpp g_focus, animated g_fx): choosing a section, the page shows as a dimmed preview (no row
  lit, grey title, grey border); inside, the other sections fade, the chosen one turns into a dark bar with a
  gold edge and gold letters, and the panel gets its gold border and a soft glow. A or right goes in (the bar
  flashes), B / Esc comes back, B / Esc on the list goes back to the game, Start / Tab from anywhere. LB / RB
  (Q / E) still jump sections, as a shortcut. The menu opens on the list, on the last section used; the saves
  button (Back + Y / F1) opens straight inside SAVE STATES.
- System > **Menu style**: Two steps (default) or Quick (the old way: LB / RB sections, rows at once).
- Sections: RESUME, SAVE STATES, PICTURE, SOUND, CONTROLS, **SYSTEM** (the old GAME page: free play, region,
  language, Li Xiangfei, the rules, plus the arcade operator menu, Menu style, Menu mouse: the owner's name for
  it), ONLINE, **QUIT**. RESUME has no page: A goes back to the game and the panel slides away while it is
  chosen. QUIT opens a small box: Back to the game (chosen first) / Restart game (not online) / Quit to desktop.
  The old SYSTEM page and its second Resume are gone; "Press again to quit" with it.
- System > **Menu mouse** (off by default): copied from ReBusters 2nd. fe_window.cpp queues mouse events in the
  menu's units while the menu is open and the setting is on; the pointer shows over the menu until a controller
  button is pressed, and is hidden over the game in full screen as before (video_pointer_refresh asks Windows
  again when that changes). Clicking a section goes into it; clicking the dimmed page goes into it and chooses
  that row; pointing at a row on a lit page chooses it; arrows, sliders, cards (a second click loads), hints in
  the bottom bar and the Quit box's choices are clickable; right click is B; the wheel is up / down.
- Help lines now wrap to three lines (the SAVE STATES help ran past the panel).
Tests: `--menu-test display-list` / `quitbox` / `saves-list` pictures; `--test-keys` runs through the list, into
SOUND, back, down to QUIT, the box, Restart chosen, back to the game; mouse runs ("N:click@x@y") into SYSTEM
from its section and into PICTURE from a dimmed row. Not tried on a real controller or by hand with a mouse.

## 2026-12-04: 0.1.10, filter preview, sound in the background, sound output, pause in the background

Four options the owner chose from a list of "genuine value" ideas (no NEW tags: "it's not a shop").
- Picture > Screen filter: while that row is chosen (inside the page), a slanted card in the gap between the strip
  and the panel shows the paused game close up through the filter as it is set, captioned with the filter's name
  (the owner's choice; any row with Item.preview = 1 gets the same card, captioned with its own value). The picture
  is made by fe_d3d11.cpp draw_preview at the card's exact size in pixels (ui_d3d_preview_size, last frame's),
  from the clean picture before the menu's darkening (the arcade picture, or the copy of the Enhanced one), at two
  screen pixels per arcade line from 1080 lines up, centred a little below the middle, so scanlines and the CRT's
  beams and stripes show as they do full screen. The overlay draws it as mode 5 (cut off along the card's slant).
  A 4:3 screen has no gap: the card then sits over the strip's edge, clear of the panel, the caption on a dark tag.
- Sound > Sound in the background (on by default, as before): off makes fe_volume() 0 while the window isn't in
  front.
- Sound > Sound output: Automatic (WAVE_MAPPER, follows the Windows default) or one of the waveOut devices, by the
  whole name Windows shows (Core Audio's friendly name through DRV_QUERYFUNCTIONINSTANCEID; waveOut's own stop at
  31 letters). Kept as sound_output = NAME in settings.ini; a device that isn't plugged in means Automatic.
  Changing it closes the sound card and opens the new one straight away (audio_out_set_device).
- System > Pause in the background (off by default, the owner's choice after trying it on; above Menu style): fe_present_frame holds the game while
  another window is in front, sound card paused, "Paused while another window is in front" at the top, until the
  window is in front again. Never online, never in test runs (--frames, --test-keys, --menu-test, --shot-*, which
  run without the focus). The watchdog and the performance lines treat it like the menu's pause.
- Tests: `--menu-test filter` (Picture, Screen filter chosen) and `--menu-test "PAGE@Row label"` choose a row.
Tested: pictures of the card with each filter, Enhanced and Original, full screen and the 4:3 window; three
devices switched in a test run (log: "sound output: DELL SR (NVIDIA High Definition Audio)"...); a normal run
paused when a console window came in front. Not heard by ear.
- **Peek** (the owner's worry: a small card can't show everything, e.g. SamSho 64's widescreen choices): hold Y
  (P; the middle mouse button with Menu mouse) and the menu fades away (draw_menu's e, the backdrop's darkening
  and blur) to the paused game full size with the settings as they are; let go and it is back as it was. A tag at
  the top (PEEK, the chosen row and its value, "Let go of Y to go back to the menu") goes after 1.5 s, so the
  health bars aren't covered. "Y Peek" / "P Peek" ends the bottom bar; "Hold Y for full screen" is under the
  filter card. Off on SAVE STATES (Y deletes there), in the Quit box, while typing, while a new button is waited
  on. Held state read every frame by fe_menu_host (pad_held_all, GetAsyncKeyState). Test: `--menu-test filter-peek`.

## 2026-12-04: 0.1.11, saving on the Save states page doesn't ask

The owner found the second press before replacing a filled slot (with the question only in the help line)
annoying, and chose "Never ask": X / F5 on the SAVES page saves at once, filled slot or not, like quick save.
Deleting still asks for a second press. menu.cpp saves_key: the 'X' arming is gone. Sent to all four other
recomps' sessions the same day.

## 2026-12-04: 0.1.12, the Tabs menu style, now the default

The owner asked for a "horizontal" menu: today's look with the sections as tabs across the top. System > Menu
style is now Two steps / Quick / Tabs. Tabs works as Quick (LB / RB or Q / E change the section, rows at once,
B closes) and is drawn by draw_tab_band: a red band with PAUSE, the game's name, the PAUSED tag and the 8 tabs
(gold slanted bar gliding between them, LB / RB clickable at the ends, HEAD font if CAT doesn't fit, e.g. 4:3).
No strip down the left; the panel sits lower (TAB_BAND + 32) without its title (the tab names it), rows from
py + 84. The character art is faded INSIDE the settings panel, behind the rows, clipped to the panel's shape (the
owner's choice: first tried on the left, the owner wanted it in the panel). The filter preview card goes on the left,
up to 700 wide with half the slant. The save cards move up (y0 py + 96).
Tabs is the default (owner, after seeing it in all five recomps), for earlier installs too: settings_defaults sets
menu_style = 2 and the ini key is now pause_menu_style, so an old "menu_style = 0" is ignored once (checked: a
settings.ini with it opens in Tabs). Built in all five recomps the same day (ReSho 64's Picture sub-tabs become a
Display | Widescreen switch at the top of the rows in Tabs). README pictures retaken in Tabs over a fight
(--input-script "600=coin1;610=;700=p1start;710=;900=p1b1;910=" --menu-test-at 5800, normal speed: with
--no-throttle the 45-frame shot catches the menu still sliding in).

## 2026-12-05: 0.1.13, Shared buttons and Game buttons in the menu (from GitHub issues)

- **Shared buttons** (Controls > Show: Step buttons; settings `step_buttons_give_way`, default 1 = Just the
  attack). ReFury #1: a player put D on RB, which is also Step into foreground (D + down), so RB did D + down.
  With it on, a controller button that is on any game control (FB_UP..FB_COIN) doesn't count for the steps
  (`pad_bits` masks it), and a step key equal to a game key is ignored. Attack and step = the old behaviour.
- **Game buttons in the menu** (System; `menu_game_buttons`, default 1). ReSho64 #3 (arcade cabinets): each
  player's game keys also work the open menu: directions move (with key repeat), A ok, B back, C / D previous /
  next section, Start closes. The menu's own keys (arrows, Enter, Space, Esc, Backspace, Tab, F5, S, Delete,
  Q, E, PgUp, PgDn) always win, so P2's default S still saves on the SAVES page. Controller: a game button on a
  controller button the menu doesn't already use (not A B X Y LB RB Start Back or the D-pad) works the same way,
  for arcade sticks whose buttons sit elsewhere. `fe_menu_host.cpp` game_key_in_menu / game_pad_in_menu.
- Tests: `FATFURWA_FAKEKEY=VK` (hex) holds a key from the start and logs the game's inputs as they change.
  Step key = V (= D): Just the attack gives "D", Attack and step "down D", a step key of its own "down D".
  Menu: --test-keys 56 (V, P1's D) moved Controls -> System, 46 (F, P2 down) moved down the rows; with
  `--set menu_game_buttons=0` neither did anything. Not tested: either with a real controller or arcade stick.

## 2026-12-05: 0.1.14, Coin + Start opens the menu (arcade cabinets)

The owner asked for it after 0.1.13 (tracker 6h): cabinets' key encoders send only the game keys, so there was no
way to open the menu. fe_input.cpp `coin_start_chord()`, per player on the keyboard keys: the coin key reaches the
game when let go (3-frame pulse, as Back alone on a pad) unless Start came while it was down; Start goes through
except while coin is down; both down -> `bind_take_menu_chord()`, menu_host opens the menu, both keys hidden
until both are let go. Pads keep Back + Start.
Tests (`FATFURWA_FAKEKEY` now takes "VK:FROM-TO,..." and logs start / coin with the frame): coin alone -> coin at
release (frame 111, again at 161); coin then start -> menu, neither reached the game; start then coin -> start at
100, then the menu; P2 (6 + 2) -> menu. Not tried on a real cabinet encoder.
- Guard (from ReSho 64): with Game buttons in the menu, a game Start key-down doesn't close the menu while that
  player's coin key is held, so the chord's own Start can't shut the menu it opened. Tested with real key-downs
  (--test-keys 31) while the pretend coin was held: menu stayed open; Start after coin was let go closed it.
  The pretend keys now count displayed frames (`bind_test_frame` from menu_host_frame), so they work while paused.

## 2026-12-12: widescreen lighter on older processors (GitHub ReFury #2), not released yet

Report: i7-2600K + GTX 680, ~30 fps at the round start (blue screen) and the KO explosion, 40-50 in fights, 60 with
FATFURWA_WIDE2D_OFF=1. Their log: processor-bound (game 18-19 ms against 16.8; graphics card 6 ms), the 2D picture
9-12.5 ms a frame in Enhanced + widescreen against 3.6-4 in Original.
- Measured here (FATFURWA_PICPROF=1, new: per step of a widescreen picture every 600 frames): prepare_wide_2d was the
  biggest part, 1.23 ms of 2.8 in a fight. It drew every tilemap layer in full each frame only so stops_at_edges
  could look at 8 columns each side of both screen edges.
- Now: one pass over the lines draws only those edge columns of all four layers (g_edge_probe; draw_tilemap draws
  strips, tilemap_draw_roz_core_line writes them to g_layer_px[tm]); a layer is drawn in full only if it stops at the
  edges. Mosaic (the floor, 17DB) is handled: strips start on a block boundary. "pinned" and "blown_up" depend on
  where the whole line starts, so the core line gets line_min_x.
- Every kind at Arcade 4:3 and no replacement pictures: prepare_wide_2d returns at once (it used to do all the work
  anyway). The menu only has Fight flashes (the other kinds are hidden settings), so Fight flashes: Arcade 4:3 now
  sets every kind to 4:3 (hd3d.cpp), as the reply on #2 promised. Tested: prepare_wide_2d 0.00 ms.
- The big-sprite colour pass runs on all cores; wide_art_key's CRC is slicing-by-8 (identical results, checked
  against the bytewise one at start-up).
- Results (fast PC, Quality High, mash fight): prepare_wide_2d 1.23 -> 0.30 ms; whole picture 2.8 -> 2.0 ms; on
  full-screen-picture frames the key step 1.6 -> 0.55 ms. Arcade 4:3 everywhere: 0.
- Checks: FATFURWA_PROBE_CHECK=1 compares the strips with full draws, pixel for pixel: 0 different in 125,000 layer
  draws (mash fight + four playthroughs, fighters 0/3/7/10). Window screenshots every 20 frames 2000-6000: old vs new
  within the old build's own run-to-run noise (graphics card, at most ~30 pixels of 2 million). Headless frames
  identical. Not tried on an old processor.

## 2026-12-21: play from the zips, and Setup's Apps & features tickbox (uncommitted, not released)

- **ROMs stay zipped**: Setup copies the player's `fatfurwa.zip` and `hng64.zip` into the install's `roms` folder
  and writes `roms/zips.txt` (ROM file, zip, its name in the zip). The game unpacks what it needs into memory at
  start (`runtime/romfs.cpp`: its own zip reader and Deflate decoder, no outside library). A ROM file on disk is
  still read from disk (development tree, older installs). Setup only drops the unpacked folders after the
  installed game has started from the zips (120 headless frames); if that fails, or an entry is packed with
  something other than Deflate, it keeps them unpacked as before. Uninstall removes the copies.
- Ported from ReSho 64 2 (same day). Tests (silent): frames 600/1500/2999 byte-identical from zips and from
  unpacked ROMs; start-up 1.08 s from zips against 0.55 s; install 95 MB (was 200 MB); updating an old unpacked
  install leaves only the zips and keeps settings.ini; uninstall removes the folder.
- Uninstall also deletes `SDL2.dll` and `gamecontrollerdb.txt` now: they were left behind since controller support
  came in (ReSho 64 already had them in its list).
- **Setup tickbox** "Apps & features entry": ticked by default; unticked = no registry entry (`/noregister` starts
  it unticked); Uninstall.exe is always left in the game folder.
