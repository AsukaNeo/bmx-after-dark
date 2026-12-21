<p align="center">
  <img src="assets/bmx-after-dark-wordmark.png" alt="BMX After Dark" width="720">
</p>

<p align="center">
  <b>A recompilation of <i>BMX XXX</i> for the original Xbox, running natively on Windows.</b>
</p>

<p align="center">
  <img alt="Version: 1.0" src="https://img.shields.io/badge/version-1.0-brightgreen">
  <img alt="Platform: Windows" src="https://img.shields.io/badge/platform-Windows-blue">
  <img alt="Original: Xbox" src="https://img.shields.io/badge/original-Xbox-107C10">
  <img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-lightgrey">
</p>

<p align="center">
  <a href="https://decompbuddy.com/games/bmx-xxx-bmx-after-dark-xbox"><img alt="Listed on Decomp Buddy" src="https://decompbuddy.com/badge.svg"></a>
  <a href="https://decompbuddy.com/games/bmx-xxx-bmx-after-dark-xbox?install"><img alt="Install With Decomp Buddy" src="https://decompbuddy.com/install-button.svg"></a>
</p>

<p align="center">
  <a href="https://github.com/AsukaNeo/bmx-after-dark/releases"><b>Download</b></a>
  &nbsp;·&nbsp; <a href="https://github.com/AsukaNeo/bmx-after-dark/issues">Report a bug</a>
  &nbsp;·&nbsp; <a href="#more-ports">More ports</a>
  &nbsp;·&nbsp; <a href="https://ko-fi.com/asukaneo">Support on Ko-fi</a>
</p>

> [!NOTE]
> **Version 1.0.** Every level loads and rides at 60 fps on the GPU renderer. The optional extra levels are still in beta. If you hit something, please [report problems](https://github.com/AsukaNeo/bmx-after-dark/issues).

## About

*BMX XXX* (2002) is Z-Axis's adults-only BMX game, built on the engine of *Dave Mirra Freestyle BMX 2* and *Aggressive Inline*. **BMX After Dark** turns its Xbox code into C and compiles it for a modern PC, so it runs natively, no emulator, with widescreen and higher resolutions on top. If you also own *Aggressive Inline* or *Dave Mirra Freestyle BMX 2*, their levels and music can come along too. Bring your own copies: nothing from any game is included here.

## Status

- ✅ The Hardcore Tour on all eight levels, menus, movies, audio, controller with rumble, keyboard
- ✅ GPU renderer (Vulkan by default, Direct3D 11 as the fallback) at up to 8x the Xbox resolution, widescreen (16:9, 16:10, 21:9) with a field of view setting
- ✅ SMAA or FXAA, AMD FSR 1, HUD and menu upscaling, brightness, RetroArch shaders, frame generation
- ✅ The settings menu shared by every AsukaNeo port, with prompts for Xbox and PlayStation pads or the keyboard
- ✅ Free ride on any level: hold **Y** while you pick it on the level select (no clock, no challenges)
- ✅ Every movie and special mode unlocked from the start (modes left off; each can be switched in the ini)
- 🚧 Extra levels and music from *Aggressive Inline* and *Dave Mirra Freestyle BMX 2* (beta, below)
- ✅ Saving and loading a career
- 🚧 In widescreen, the level goal screens are stretched sideways
- 🚧 Not yet tested by hand: the park editor, multiplayer
- ⛔ No online play, and none planned

## Extra levels and music

Give the setup your own *Aggressive Inline* and *Dave Mirra Freestyle BMX 2*, and their levels join the level select after BMX XXX's own eight:

- **9 from *Aggressive Inline***: Movie Lot, Industrial, Civic Center, Boardwalk, Cannery, Airfield, Tutorial, Museum, Zoo
- **10 from *Dave Mirra Freestyle BMX 2***: Woodward, Airport, Cloverleaf, Devils Peak, Galloon, Train Yard, Commercial, Greenville, Swamp Trail, Venice Beach
- **23 songs**: both games' soundtracks, each as its own custom soundtrack. With **Every soundtrack** on (the Gameplay tab, on by default) they play in turn with BMX XXX's own songs, and the corner card names each song and its artist

They play as free rides. The levels were never designed for *BMX XXX*; they work because the three games share one engine, so expect rough spots. Their level select picture and description are placeholders for now. The same idea runs the other way in [Aggro Royale](https://github.com/AsukaNeo/aggro-royale), which brings these games' levels into *Aggressive Inline*.

## What you need

- *BMX XXX* for the original Xbox, **North American release** (version 1), as a disc image (`.iso`) or its files (`default.xbe` and the `media` folder)
- Optional: *Aggressive Inline* and/or *Dave Mirra Freestyle BMX 2* for the original Xbox (North American), the same way
- Windows 10 or 11, 64-bit, and a graphics card with Vulkan 1.3 or Direct3D 11

## Setting it up

Run **`bad_setup.exe`**. If your games sit next to it, it finds them on its own; if not, point each row at the game's folder or disc image.

- **BMX XXX** is the one you need. The setup checks it's the right release before copying anything. A disc image gets unpacked into a `game` folder; a folder is just used where it is.
- **Aggressive Inline** and **Dave Mirra Freestyle BMX 2** are optional. Tick one and its levels and music are converted into the `mods` folder. Untick it and press Build again to take them out.

Press **Build**, then **Play**. (For plain *BMX XXX* you can skip the setup: `bmx_after_dark.exe` asks for your copy the first time.) For scripts: `bad_setup --build --xxx <game> --ai <game> --dm2 <game>`, with `--no-ai` or `--no-dm2` to take one out.

## Build it yourself

You need [Build Tools for Visual Studio 2022](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022) with **Desktop development with C++**, [Python 3.8+](https://www.python.org/downloads/) and [Git for Windows](https://git-scm.com/download/win).

1. Clone this repository, and next to it the toolkit at its supported version, with this project's patch:
   ```bash
   git clone --branch v0.19.0 https://github.com/sp00nznet/xboxrecomp.git
   cd xboxrecomp && git apply ../bmx-after-dark/patches/xboxrecomp-local.patch
   ```
2. Put your game in `bmx-after-dark/game` (`default.xbe` and its `media` folder).
3. In Git Bash, in `bmx-after-dark`: `./lift.sh` turns the game's code into C in `src/recomp/gen/`. It is made from your copy and never committed.
4. `cmake -S . -B build -A x64`, then `cmake --build build --config Release`.
5. Run `build/Release/bad_setup.exe`, then `build/Release/bmx_after_dark.exe`.

`./run.sh <name>` runs the build with its log in `logs/<name>.log` and lists any crashes or missing functions it hit. `tools/debug/` holds the scripts that drive the game for tests, and `tools/levels/` the level converters in Python (the setup's are the same in C).

## Controls

Any Xbox-style controller works as player 1, and so do the DualShock 4 and DualSense, by USB or Bluetooth, with rumble (the settings' Controls tab has the PlayStation pad switch, and the System tab a master volume). On the keyboard: **Enter** = Start, **Z X C V** = A B X Y, **WASD** to move, the arrow keys for the d-pad. **F10** (or Back+Start) opens the settings, **F7** hides or shows the HUD, **Alt+Enter** or **F11** switches between windowed and full screen, **F12** takes a screenshot.

## Settings

Settings are on the launcher's title card, or **F10** while you play; they are saved in `bmxafterdark.ini` next to the game. Under `[game]`:

| Key | Default | |
|---|---|---|
| `skip_intros` | 0 | 1 skips the Z-Axis logo and the intro movie |
| `unlock_movies` | 1 | every movie in Extras > Movies |
| `unlock_modes` | 1 | every special mode in Extras > Special Modes, switched off |
| `topless_rider` | 1 | the topless create-a-rider top (Rider Editor, female, Shirts > Almost Nude, change colour), switched on once |
| `unlock_all` | 0 | every level, rider, bike and movie from a fresh career |

The **Gameplay** tab, saved under `[gameplay]` and never in the game's saves:

- **Every soundtrack** (on by default): the imported songs play as well as BMX XXX's own. Off keeps to the game's own soundtrack, as the original does.
- **Shuffle**: the songs in a random order, each once before any repeats.
- **Song titles** (on by default): the song and its artist in the corner for a few seconds when one starts.
- **Hide HUD**, or **F7** as you ride: no score, meters or trick names, for clean screenshots. The pause menu still shows.

## More ports

The other Xbox games I've recompiled to run natively on Windows. Each one
needs your own copy of the game.

| Port | Plays |
|---|---|
| [Exonerated](https://github.com/AsukaNeo/Exonerated) | *Deathrow* |
| [Aggro Royale](https://github.com/AsukaNeo/aggro-royale) | *Aggressive Inline* |
| [Famous Biker 2](https://github.com/AsukaNeo/famous-biker-2) | *Dave Mirra Freestyle BMX 2* |
| [AgesGT Offline](https://github.com/AsukaNeo/agesgt-offline) | *Sega GT Online* |
| [Titanium Legion](https://github.com/AsukaNeo/titanium-legion) | *Steel Battalion* (alpha in progress: the first mission plays) |
| [IronWing](https://github.com/AsukaNeo/ironwing) | *GunValkyrie* (beta) |
| [Swords to a Gunfight 2](https://github.com/AsukaNeo/swordstoagunfight2) | *Unreal Championship 2* (beta) |

All of them, new ones included, are listed at
[github.com/AsukaNeo](https://github.com/AsukaNeo). In the game,
**Settings > About** has the same links.

## Thanks

- [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) by sp00nz and contributors, the toolkit this is built on
- The ports this project learned from, credited in [NOTICE](NOTICE)

## Support

If you enjoy this, you can support the work on [Ko-fi](https://ko-fi.com/asukaneo).

## AI assistance

AI (**Claude Opus 5.5**) was used as a development assistant for the intensely time-consuming recompilation work, to make this project a reality sooner. Human-made decompilation projects are the gold standard. View the use of AI in this project in whatever way feels most appropriate to you.

## Legal

BMX After Dark is MIT-licensed (see [LICENSE](LICENSE)). It is an independent fan project, not affiliated with the rights holders of *BMX XXX*, *Aggressive Inline* or *Dave Mirra Freestyle BMX 2*, or with Microsoft. It contains no game code, data or music and works only with your own copies.
