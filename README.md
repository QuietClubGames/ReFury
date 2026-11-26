# ReFury

**Fatal Fury: Wild Ambition, rebuilt for Windows.** An unofficial PC version of SNK's 1999 Hyper Neo Geo 64
arcade fighter, made the same way as [ReBuriki](https://github.com/QuietClubGames/ReBuriki) and ReSho 64: the
arcade program is translated into a native Windows program (a *static recompilation*), with the arcade
hardware replaced by portable code. Not an emulator.

> **This does not include the game.** You need your own legally obtained copies of two arcade ROM sets, as
> MAME names them: `fatfurwa.zip` (Fatal Fury: Wild Ambition / Garou Densetsu: Wild Ambition, rev. A) and
> `hng64.zip` (the Hyper Neo Geo 64 system ROMs). Setup builds the game from them on your PC.

**Status: just started (2026-11-26).** The project is set up from ReSho 64's code and pointed at the
Fatal Fury ROMs. It does not build or run yet. [NOTES.md](NOTES.md) has the plan and what is known so far.

## What it will add

The same as the other recomps:

- **Sharper 3D**: fighters redrawn on your graphics card at your screen's resolution (F9 switches back to the
  arcade's own picture).
- **Widescreen** fights, with the health bars where the arcade put them or at the screen edges.
- **Display options**: window, borderless or exclusive full screen; 4:3, stretched or whole-number scaling;
  sharp, smooth, scanline or CRT filter.
- **Regions**: Japan, USA, World or Korea, from the menu.
- **Controls**: keyboard and Xbox-style controllers for two players, ready-made layouts and full remapping.
- **Arcade settings in a menu**: free play, difficulty and the rest of the operator's options.
- **Online play (experimental)**: two players with rollback, connecting directly.

## Install

1. Unzip `ReFury-Setup.zip` anywhere and run `Setup.exe`.
2. Choose your `fatfurwa.zip` and `hng64.zip` and where to install, then press **Install**.

Setup checks the ROMs by checksum, builds the game on your PC and adds shortcuts. Nothing is downloaded.

## For developers

- [docs/DEVELOPING.md](docs/DEVELOPING.md): building from source, the tools, the test options.
- [NOTES.md](NOTES.md): the working diary.

## Credits

Made with Claude, Anthropic's AI model. It stands on [MAME](https://www.mamedev.org/) and its Hyper Neo Geo 64
driver (the hardware code is ported from it), [N64Recomp](https://github.com/N64Recomp/N64Recomp) by Wiseguy,
[ReBuriki](https://github.com/QuietClubGames/ReBuriki), ReSho 64 and
[ReLayer](https://github.com/QuietClubGames/ReLayer). Licences: [LICENSE.md](LICENSE.md).

<sub>A fan project, not affiliated with or endorsed by SNK. Fatal Fury, Garou Densetsu and Hyper Neo Geo 64
are trademarks of their owners.</sub>
