<div align="center">

<img src="docs/images/icon.png" alt="" width="96">

# ReFury

**Fatal Fury: Wild Ambition, rebuilt for Windows.**<br>
An unofficial PC version of SNK's 1998 Hyper Neo Geo 64 arcade fighting game.

[![Latest release](https://img.shields.io/github/v/release/QuietClubGames/ReFury?include_prereleases&label=download&style=for-the-badge&color=f27b2b)](../../releases)
[![Downloads](https://img.shields.io/github/downloads/QuietClubGames/ReFury/total?style=for-the-badge&color=4c8bf5)](../../releases)
![Windows](https://img.shields.io/badge/Windows-10%20%2F%2011-0078D6?style=for-the-badge&logo=windows&logoColor=white)
[![Licence](https://img.shields.io/badge/licence-MIT%20%2B%20MAME's-6e7781?style=for-the-badge)](LICENSE.md)

**[Download](../../releases)** · [Install](#install) · [How to play](#how-to-play) · [Controls](#controls) · [The menu](#the-menu) · [Playing online](#playing-online-experimental) · [Troubleshooting](#troubleshooting)

<img src="docs/images/fight_geese.png" alt="Terry against Geese in his dojo, widescreen and enhanced graphics" width="820">

</div>

> [!IMPORTANT]
> ReFury does **not** include the game. You need your own legally obtained copies of two arcade ROM sets, as
> MAME names them: `fatfurwa.zip` (Fatal Fury: Wild Ambition / Garou Densetsu: Wild Ambition) and `hng64.zip`
> (the Hyper Neo Geo 64 system ROMs). Setup builds the game from them on your PC. The download contains only
> ReFury's own code and the open-source tools it uses.

> [!TIP]
> **The pause menu:** press **Tab** or **Esc** (on a controller, **Back + Start**). Choose a section with the
> D-pad or arrow keys, **A** / **Enter** to go in, **B** / **Esc** to come back. The mouse can work it too
> (System > Menu mouse).

> [!WARNING]
> **This is an early test release.** In automated tests every fighter plays through arcade mode to their
> ending, and online play stays in step through simulated bad connections. **Online play is experimental:** it
> has only been tested with two copies of the game on one PC, never between two real PCs over the internet.
> Reports of how it works for you are very welcome.

## Contents

- [What ReFury adds](#what-refury-adds)
- [The game](#the-game)
- [What you need](#what-you-need)
- [Install](#install), [update](#updating) and [uninstall](#uninstalling)
- [How to play](#how-to-play)
- [Controls](#controls)
- [Widescreen](#widescreen)
- [The menu](#the-menu)
- [Save states](#save-states)
- [Arcade settings](#arcade-settings)
- [Playing online (experimental)](#playing-online-experimental)
- [Your files](#your-files)
- [Troubleshooting](#troubleshooting)
- [Known gaps](#known-gaps)
- [For developers](#for-developers)
- [About and credits](#about-and-credits)

## What ReFury adds

| | |
|---|---|
| **Sharper 3D** | The fighters and arenas are redrawn on your graphics card at your screen's resolution. Or keep the original picture (F9 switches). |
| **Widescreen** | Fights fill a 16:9 screen with more of each arena at the sides, with the health bars where the arcade put them or at the screen edges. Flashes and full-screen effects fill the width too. |
| **Your screen, your way** | Window, borderless or exclusive full screen; 4:3, stretched or pixel-perfect scaling; sharp, smooth, scanlines or a CRT look. |
| **Li Xiangfei unlocked** | The hidden fighter is on the select screen, on by default (menu, System page). |
| **Controllers** | **Most pads work**: Xbox, PlayStation, Switch, 8BitDo, Saturn and Genesis adapters, arcade sticks (through SDL). The Neo Geo layout on the face buttons, the **sidestep on the bumpers**, a second ready-made layout and full remapping. |
| **Save states** | 8 slots with a picture of each moment, quick save and load from the keyboard or the controller, and undo for a load. See [Save states](#save-states). |
| **A pause menu** | Everything above in one place, with a controller, the keyboard or the mouse; hold one button to peek at the game behind it. See [The menu](#the-menu). |
| **Arcade settings in a menu** | Free play, difficulty, timer speed, damage, rounds to win, violence, language, region and the rest of the operator's options. |
| **Online play (experimental)** | Two players over the internet or a home network, with rollback. See [Playing online](#playing-online-experimental). |
| **Native** | Not an emulator: the arcade code is recompiled into a Windows program. |

<div align="center">
<img src="docs/images/mai.png" alt="Against Mai at the waterfall" width="400"> <img src="docs/images/joe.png" alt="Against Joe at sunset" width="400">
<img src="docs/images/yamazaki.png" alt="Against Yamazaki" width="400"> <img src="docs/images/ko.png" alt="A K.O. in Geese's dojo" width="400">
</div>

## The game

*Fatal Fury: Wild Ambition* (*Garou Densetsu: Wild Ambition* in Japan) is SNK's 1998 retelling of the first
Fatal Fury on the Hyper Neo Geo 64 board, the series' first fully 3D game: Terry Bogard, Andy Bogard and Joe
Higashi enter the King of Fighters tournament in Southtown to take on Geese Howard. Twelve fighters, a sidestep
into the background or the foreground, an arcade mode ending in Geese Tower, and an ending for every fighter.

<div align="center">
<img src="docs/images/title.png" alt="The title screen" width="400"> <img src="docs/images/select.png" alt="The select screen" width="400">
</div>

## What you need

- 64-bit Windows 10 or 11.
- A graphics card with Direct3D 11.
- Your own `fatfurwa.zip` and `hng64.zip` (see the note at the top).
- About 500 MB of free disk space while installing. The installed game takes about 95 MB.
- A keyboard, or game controllers: Xbox, PlayStation, Switch, 8BitDo, Saturn / Genesis adapters, arcade sticks and
  most other USB pads.

## Install

1. Download **`ReFury-Setup.zip`** from the [latest release](../../releases) and unzip the whole folder anywhere.
2. Run **`Setup.exe`**.
3. Choose your `fatfurwa.zip` and `hng64.zip` and where to install, then press **Install**.

Setup checks the ROMs, builds the game from them on your PC and adds desktop and Start menu shortcuts and
an entry in Windows' installed programs (Apps & features); untick any of the three to skip it. It
takes a minute or two. No administrator rights are needed and nothing is downloaded: everything Setup uses
is in the folder you unzipped, which you can delete afterwards. Setup also makes the game's icon (Terry) from
your own ROMs, so the download holds none of the game's artwork. It keeps a copy of your two zips in the
game's `roms` folder, and the game reads them from there as it starts (the whole install is about 95 MB).

Any MAME version's sets work as long as they are complete: Setup finds the files it needs by checksum,
whatever they are named. `hng64.zip` must include the I/O board file `tmp87ph40an.bin`.

> [!NOTE]
> Setup isn't code-signed, so Windows may show **"Windows protected your PC"**. Choose **More info**, then
> **Run anyway**. If your antivirus blocks `Setup.exe`, that is an automatic guess about new, unsigned
> programs: allow it in the antivirus's history list and run Setup again.

### Updating

Download the new `ReFury-Setup.zip` and install into the same folder as before. Your settings, controls and
the arcade's saved records are kept.

### Uninstalling

**Windows Settings → Apps → ReFury → Uninstall**, or run `Uninstall.exe` in the install folder (the
only way if you unticked the Apps & features entry). It asks whether to keep your settings, and removes only
the game's own files.

## How to play

1. Start the game from its shortcut. It boots like the arcade machine, into the intro and the title.
2. **Insert a coin**, then press **Start**. With **Free play** on (menu, System page), Start alone is enough.
3. Pick your fighter and fight. A second player can join at any time with their own coin and Start.

The cabinet has a stick and four buttons: **A** punch, **B** kick, **C** strong attack, and **D**, which with
the stick up or down sidesteps into the background or the foreground. The game's own **How to play** demo,
before the select screen, shows the basics.

## Controls

### Controllers

The first controller connected is player 1, the second player 2. ReFury reads controllers through
[SDL](https://www.libsdl.org/) and the community [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB),
so thousands of pads and adapters are recognised with their buttons in the right places: Xbox, PlayStation,
Switch, 8BitDo, the Mayflash Saturn adapter, Retro-Bit Genesis pads, arcade sticks and more. Each is shown in
the menu by its own name and uses the layout below as if it were an Xbox pad (A at the bottom, B on the right,
X on the left, Y at the top).

A pad that isn't in the list still works: it becomes a controller the first time you press one of its buttons
(so keyboards that also present a "gamepad" don't take a player's place), with its buttons 1-4 as A, B, X, Y.
Set it up on the Controls page.

| | Standard (default) | Alternative |
|---|---|---|
| Move | Left stick or D-pad | Left stick or D-pad |
| A (punch) | A | X |
| B (kick) | B | A |
| C (strong attack) | X | Y |
| D (with the stick: sidestep) | Y | B or RB |
| Step into the background | LB | LB |
| Step into the foreground | RB | LT |
| Start / insert coin | Start / Back | Start / Back |
| Menu | Back + Start | Back + Start |

**Step buttons:** the arcade sidesteps with D and the stick up or down. The step buttons do it in one press:
**LB** into the background, **RB** into the foreground. D + up / down still works. They are on by default;
**Controls → Show: Step buttons** switches them off or moves them to other buttons or keys.
If you give a step button's button to an attack too (say D on RB), **Shared buttons: Just the attack** (the
default) makes it do only the attack; **Attack and step** does both.

**Arcade cabinets:** press **Coin + Start** together to open the menu (for cabinets with no Esc or Tab key). With **System → Game buttons in the menu** (on by default) the keys and buttons you set
for playing also work the pause menu: the stick moves, A chooses, B goes back, C and D change section, Start
returns to the game.

<img src="docs/images/controls.png" alt="The Controls page" width="420" align="right">

### Keyboard

| | Player 1 | Player 2 |
|---|---|---|
| Move | Arrow keys | R F D G |
| A / B / C / D | Z / X / C / V | A / S / Q / W |
| Start / insert coin | 1 / 5 | 2 / 6 |
| Menu | Tab or Esc | |

### Changing controls

On the menu's Controls page, choose **Player** and the control, and press Enter (A on a controller). Then
**press the button or key you want**: it replaces the old one and the box closes. To give a control a second
button (up to three), **hold LB** while pressing it; LB on its own, pressed and let go, becomes the button.
Esc cancels. **Restore defaults** puts both players back on the original keys and the Standard scheme.

<br clear="right">

## Widescreen

<img src="docs/images/widescreen.png" alt="The Picture page with the widescreen settings" width="420" align="right">

Set **Picture → Picture shape** to **Widescreen** (it needs Enhanced graphics). Fights then fill a 16:9 screen
and show more of each arena; screens the arcade drew for 4:3 only (the title, the select screen, the intro's
letterboxed scenes) stay 4:3 in the middle. Three more settings sit at the bottom of the **Picture** page:

- **Health bars**: where the health bars, portraits and power gauges go. **Screen edges** puts them out at the
  corners of the wide picture; **Arcade position** keeps them where the arcade had them, nearer the middle.
- **Fight flashes**: flashes and full-screen effects during fights, like the blue "WILD AMBITION" screen and
  the white flash before a round. **Stretched** widens them to cover the whole screen; **Edges stretched** widens
  only their outer parts, so text in the middle keeps its shape; **Arcade 4:3** leaves them at the arcade's size.
- **Sides on 4:3 screens**: the title, select, versus and other screens the arcade only drew for 4:3 stay 4:3 in
  the middle, with **black** sides or a dark, **blurred** copy of the screen.

<br clear="right">

## The menu

<img src="docs/images/menu_list.png" alt="The pause menu: the sections as tabs across the top, the Picture page open" width="420" align="right">

Press **Tab** or **Esc** on the keyboard, **Back + Start** on a controller, or **Coin + Start** on an arcade cabinet. The game pauses while the menu
is open. The sections are tabs across the top; the chosen section's settings are on the right, with one of the
fighters' pictures (made from your ROMs) faded in behind them.

| | Controller | Keyboard | Mouse (System > Menu mouse) |
|---|---|---|---|
| Change section (tab) | LB / RB | Q / E | Click the tab |
| Choose a setting | D-pad or stick up / down | Arrow keys up / down | Point at it |
| Change it | Left / right, or A | Left / right, Enter | Click (‹ › step a value) |
| Back to the game | B or Start | Esc or Tab | Right click, or click RESUME |

Hold **Y** (**P** on the keyboard) to **peek**: the menu fades away and the paused fight shows full size with the
settings as they are now; let go and the menu comes back where it was.

Prefer a different layout? **System > Menu style** also has **Two steps** (the sections down the left: choose
one, press A to go in, B to come back) and **Quick** (the sections down the left, LB / RB to change them).

<br clear="right">

<img src="docs/images/menu.png" alt="The Picture page, with the screen filter's preview card on the left" width="400"> <img src="docs/images/peek.png" alt="Peek: the menu faded away, the paused fight full size" width="400">
<img src="docs/images/sound.png" alt="The Sound page" width="400"> <img src="docs/images/system.png" alt="The System page" width="400">
<img src="docs/images/quit.png" alt="The Quit box" width="400">

*Left to right: choosing a screen filter shows the paused fight through it on a big card on the left; holding Y (P) to peek;
the Sound page; the System page; the Quit box.*

| Section | What's there |
|---|---|
| **Resume** | Straight back to the fight |
| **Save states** | 8 slots with a picture of each moment |
| **Picture** | Window / borderless / exclusive full screen, window size, monitor, picture shape (4:3, stretch, whole-number, widescreen), enhanced or original graphics, quality, screen filter (with a preview card showing the paused fight close up through it), frame pacing (the arcade's 59.43 Hz, or your display's vsync), graphics card, frame-rate counter; widescreen: health bars, fight flashes, sides on 4:3 screens |
| **Sound** | Volume, mute, sound in the background (on / off), sound output (Automatic or any of the PC's speakers, headphones, TVs) |
| **Controls** | Controller schemes (Standard, Alternative), keys and buttons for each player, step buttons (and Shared buttons), sticks, dead zone, save state buttons, restore defaults |
| **System** | Free play, region, language, Unlock Li Xiangfei, the arcade's fight settings (below), the arcade's operator menu, pause in the background, Menu style (Tabs, Two steps, Quick), Game buttons in the menu, Menu mouse |
| **Online** | Experimental. Host a game, join one by address, input delay, this PC's address, leave |
| **Quit** | A small box: back to the game, restart the game, or quit to the desktop |

| Key | Does |
|---|---|
| Alt+Enter or F11 | Window / full screen |
| F9 | Enhanced graphics on / off |
| F2 | The arcade's Test button (operator menu) |
| 9 | The arcade's Service button |

## Save states

<img src="docs/images/saves.png" alt="The Save states page with three slots filled" width="420" align="right">

Save the fight at any moment and go back to it later, even after closing the game. There are **8 slots**, each
with a small picture of the moment and the date.

| | Keyboard | Controller |
|---|---|---|
| Quick save (into the chosen slot) | F5 | Back + RB |
| Quick load (from the chosen slot) | F8 | Back + LB |
| Choose the slot | F6 / F7 | Back + D-pad left / right |
| Undo a load (press again to redo) | F4 | Back + LT |
| Open the Save states page | F1 | Back + Y |

On the menu's **Save states** page: **A** (Enter) loads the chosen slot, **X** (F5) saves the paused moment into
it, **Y** (Delete) deletes it. Saving replaces what's in the slot straight away; deleting asks for a second press. The buttons can
be changed on **Controls > Save states**. Save states are off during online play.

<br clear="right">

## Arcade settings

The arcade machine had an operator's menu for the owner of the cabinet. ReFury puts its settings on the pause
menu's **System** page and keeps them in the arcade's own save memory, so they agree with the
original menu (still there: System > Arcade operator menu, or F2).

- **Free play**: Start alone begins a game.
- **Region**: Japan, USA, World or Korea: which of the board's BIOS chips to use (the warning screen, the
  copyright line). Applies after a restart. New installs start on USA.
- **Language**: English or Japanese.
- **Unlock Li Xiangfei**: the hidden fighter on the select screen (at the left of the bottom row). Never
  written to the arcade's save memory.
- **Difficulty**, **timer speed**, **damage** (against the CPU and in versus), **rounds to win** (against the
  CPU and in versus), **event mode** (for tournaments), **violence** (on by default; the Korea region always
  has it off, as the arcade does), **sound in the title demo**.

## Playing online (experimental)

**This part is experimental.** It has been tested with two copies of the game on one PC, through simulated
slow and unreliable connections (up to 120 ms and 5% of packets lost, including long runs through whole
fights), and the two stayed in step every time. It has not yet been played between two real PCs. It connects
the two players' PCs directly: there is no server, lobby or matchmaking.

Two players, each on their own PC with their own copy. One hosts and is player 1; the other joins and is
player 2. Each plays with their own Player 1 controls: keys or first controller.

1. **Host:** open the menu, go to **Online**, choose **Host a game**. The game restarts and shows a waiting
   screen with your address.
2. **Joiner:** on the Online page choose **Address to join**, type the host's address (Enter to start typing,
   Ctrl+V pastes), then **Join a game**.
3. The game starts from power on for both of you, with the host's settings (the Xiangfei unlock included).
   Free play on the host saves putting in coins.

- **Same network:** the joiner types the address the host's waiting screen shows.
- **Over the internet:** the host's router must forward **UDP port 7600** to the host's PC, or both players use
  a virtual-LAN tool such as Tailscale, ZeroTier or Radmin VPN.
- **Windows Firewall** asks the first time you host. Choose Allow.
- **Both players need the same region**, the same ROM sets and the same version of ReFury.
- **Input delay** (Online page, the host's choice): 2 suits most connections. Raise it if the picture often
  jumps.

<details>
<summary><b>How it works, briefly</b></summary>

Both copies run the whole game from power on with the same settings, and send each other only what each
player presses. Each plays your own presses a couple of frames late (the input delay), which is usually
enough for the other player's to arrive in time. When they are late, the game carries on with a guess; if the
guess was wrong, it goes back to its saved state from that moment (the whole machine, the sound board
included) and replays the frames since, in a few thousandths of a second. That is "rollback". Every second
the two copies compare a fingerprint of the game's memory, to be sure they are still playing the same game.
</details>

## Your files

The game keeps everything in its install folder. It sends nothing over the internet except, in an online
game, your controls to the other player.

| File | What it is |
|---|---|
| `settings.ini` | The pause menu's settings |
| `controls.ini` | Keys, controller buttons and schemes. It can be edited by hand; the comments at its top explain it |
| `nvram.bin` | The arcade's own save memory: operator settings and high scores |
| `roms\` | Copies of your `fatfurwa.zip` and `hng64.zip`, and `zips.txt`, Setup's list of what is where in them |
| `menu_art.png` | Optional: put your own picture here to use it behind the pause menu |
| `SDL2.dll`, `gamecontrollerdb.txt` | Controller support. A newer `gamecontrollerdb.txt` from SDL_GameControllerDB can replace this one |
| `fatfurwa.log` | What happened in the last run. `fatfurwa.old.log` is the run before |
| `setup.log` | What Setup did |

To start completely fresh, delete `settings.ini`, `controls.ini` and `nvram.bin` while the game is closed.

## Troubleshooting

<details>
<summary><b>Setup says a ROM file is missing or wrong.</b></summary>

Setup names the file. Both sets must be complete, and `hng64.zip` must include the I/O board file
`tmp87ph40an.bin` (older MAME sets don't have it).
</details>

<details>
<summary><b>My controller isn't detected, or its buttons are in odd places.</b></summary>

Press any button on it: pads that aren't in the controller list wait for a first press. Then set its buttons
on the Controls page (one press per control). A newer `gamecontrollerdb.txt` from
[SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) in the install folder may know it.
Please report pads that don't work, with `fatfurwa.log` (it names every controller it sees).
</details>

<details>
<summary><b>Widescreen doesn't change anything.</b></summary>

Widescreen needs **Enhanced graphics** (Display page, or F9). Only fights are widened; the title, select and
intro screens stay 4:3.
</details>

<details>
<summary><b>The picture looks wrong.</b></summary>

Press **F9** to switch between Enhanced and Original graphics. If Original is right and Enhanced is not,
update your graphics driver, and please report it with `fatfurwa.log`.
</details>

<details>
<summary><b>The game runs slowly.</b></summary>

Set **Quality** to Auto (Display page): it starts sharp and steps down by itself if your graphics card can't
keep full speed. On a handheld PC or an older laptop, choose **Low**: the arcade's own resolution with no edge
smoothing. Original graphics (F9) is lighter still. On an older processor, widescreen fights are the heaviest
part: **Fight flashes: Arcade 4:3** (Picture page) lightens them. If it is still slow, please report it with `fatfurwa.log`:
every 10 seconds it notes the speed and how long the processor and the graphics card took for each frame.
</details>

<details>
<summary><b>Steam Deck and Linux.</b></summary>

ReFury is made for Windows, but runs through Steam's Proton. Add `Setup.exe` to Steam as a non-Steam game,
force a Proton version in its Compatibility settings and install; then do the same for `fatfurwa.exe` in the
install folder. On the Deck, set **Quality** to Low (or keep Auto), use borderless full screen, and on the OLED
model set the screen to 60 Hz in the Performance menu so the game's 59.43 frames a second show evenly. Not
tested on a Deck by us: reports and logs welcome.
</details>

<details>
<summary><b>No sound.</b></summary>

Check Volume and Mute on the Audio page, and which device Windows is playing to.
</details>

If something else goes wrong, please [open an issue](../../issues) and attach `fatfurwa.log` from the install
folder, and `setup.log` if the problem was with installing. For an online problem, the logs from both players
help.

## Known gaps

- Not yet compared frame by frame with a real arcade board; reports of anything that looks or sounds wrong are
  welcome.
- Online play is experimental (see the top), for two players, and connects directly (no lobby).
- In widescreen, the CREDITS counters sit at the arcade's 4:3 places until a round's health bars appear.
- The PlayStation version's extras (its arranged soundtrack, Duck King and Mr. Karate) are not included.
- Setup is not code-signed. Windows only.

## For developers

- [docs/DEVELOPING.md](docs/DEVELOPING.md): building from source, the tools, the test options.
- [NOTES.md](NOTES.md): the working diary. It records what was found in the game and the hardware, and why
  things are the way they are.

## About and credits

ReFury is made the same way as [ReBuriki](https://github.com/QuietClubGames/ReBuriki),
[ReBusters 2nd](https://github.com/QuietClubGames/ReBusters2nd) and ReSho 64: the arcade program is translated
into a native Windows program (a *static recompilation*), and portable code stands in for the arcade hardware.

Made with Claude, Anthropic's AI model. It stands on [MAME](https://www.mamedev.org/) and its Hyper Neo Geo 64
driver (the hardware code is ported from it), [N64Recomp](https://github.com/N64Recomp/N64Recomp) by Wiseguy,
[SDL](https://www.libsdl.org/) and [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) for controllers,
[ReBuriki](https://github.com/QuietClubGames/ReBuriki) and [ReLayer](https://github.com/QuietClubGames/ReLayer).
Licences: [LICENSE.md](LICENSE.md).

<sub>A fan project, not affiliated with or endorsed by SNK. Fatal Fury, Garou Densetsu and Hyper Neo Geo 64
are trademarks of their owners.</sub>
