BMX AFTER DARK {version}
A recompilation of BMX XXX for the original Xbox, running natively on
Windows.
https://github.com/AsukaNeo/bmx-after-dark

This is a beta. Every level loads and rides; expect rough edges.
Report problems at https://github.com/AsukaNeo/bmx-after-dark/issues
(describe what happened; never attach game files).

WHAT YOU NEED
  - Your own copy of BMX XXX for the original Xbox, North American release
    (version 1): its disc image (.iso), or its files (default.xbe and the
    media folder). Nothing from any game is included in this download.
  - Optional, for the extra levels and music: your own Aggressive Inline
    and/or Dave Mirra Freestyle BMX 2 for the original Xbox (North American),
    the same way.
  - Windows 10 or 11, 64-bit, and a graphics card with Direct3D 11.

FIRST START
  1. Unzip this folder anywhere you like.
  2. Double-click bad_setup.exe. It finds game copies next to it; otherwise
     choose each one's folder or disc image:
       - BMX XXX (needed). BMX After Dark checks it is the supported
         release, then unpacks a disc image into a "game" folder here, or
         uses a folder where it is.
       - Aggressive Inline, Dave Mirra Freestyle BMX 2 (optional, see below).
  3. Press Build, then Play.
  Only playing BMX XXX? You can also just double-click bmx_after_dark.exe and
  choose your copy when it asks.

EXTRA LEVELS AND MUSIC (BETA)
  Give the setup your own Aggressive Inline and Dave Mirra Freestyle BMX 2
  and their levels join the level select, after BMX XXX's own eight: 9 from
  Aggressive Inline and 10 from Dave Mirra 2. Their songs join the music as
  two more soundtracks, and with Every soundtrack on (Settings > Gameplay,
  on by default) they play in turn with BMX XXX's own. Either game on its
  own works too. Untick a game and
  press Build again to take its extras out.

  The extra levels are free rides: no clock, no challenges. They work because
  all three games share Z-Axis's engine; they were never designed for BMX
  XXX, so expect rough spots. Their level select picture and description are
  placeholders.

WHAT'S DIFFERENT FROM THE XBOX
  - Free ride on any level: hold Y while you press A on the level select. No
    clock, no score, no challenges.
  - Every movie in Extras > Movies is unlocked from the start.
  - Every special mode in Extras > Special Modes is unlocked, switched off:
    turn the ones you want on there. The Park Editor appears in the main
    menu.
  - The topless create-a-rider top is unlocked: Rider Editor, a custom
    rider, Gender: Female, then Style > Upper > Shirts > Almost Nude and
    change its colour. Turn it off with Topless Girl in Special Modes.
  - Each of these has a switch under [game] in bmxafterdark.ini.

SETTINGS
  Settings on the title card, or F10 (Back+Start on the pad) while you play.
  Seven tabs across the top: Display, Graphics, Controls, Gameplay, Mods,
  System and About. Switch them with Q/E, Tab or the bumpers. The column on the right
  explains the selected setting.
  - Display mode: Windowed, Borderless or Fullscreen, on the monitor you
    choose. Fullscreen uses the resolution you pick.
  - The game draws on your graphics card at twice the Xbox's resolution, in
    widescreen (16:9, 16:10 or 21:9, with a field of view setting). Frame
    generation adds frames up to your display's refresh rate. It uses
    Vulkan, and Direct3D 11 if Vulkan won't start. If the picture is wrong
    on your graphics card, choose Renderer: GPU (Direct3D 11), or Software.
  - Graphics also has anti-aliasing (SMAA or FXAA), AMD FSR 1 as a window
    filter, HUD and menu upscaling for high render resolutions, Brightness
    and RetroArch shaders.
  - Pause in background (off by default).
  - HD textures: community HD packs made for the PS2 versions in PCSX2 work
    as they are. Unpack each into its own folder under texture_packs and
    switch it on in the Mods tab. BMX XXX (SLUS-20415) covers the game's
    own levels; Aggressive Inline (SLUS-20327) and Dave Mirra Freestyle BMX 2
    (SLUS-20159) cover the imported ones. texture_maps.txt says which
    pack image replaces each texture.
    The packs are not included. Aggressive Inline and Dave Mirra 2 are by
    Bl4ckH4nd (on MediaFire), BMX XXX by mvp899 (gbatemp.net, "BMX XXX
    PCSX2 HD texture"); the README on GitHub links each one.
  - The Gameplay tab: Every soundtrack, Shuffle, Song titles (the song and
    its artist in the corner when one starts) and Hide HUD (F7 as you ride).

CONTROLS
  Any Xbox-style controller works as player 1. Keyboard: Enter = Start,
  Z X C V = A B X Y, WASD to move, arrow keys for the d-pad.
  F10 (or Back+Start on the pad): settings, with Exit to Windows
  Alt+Enter or F11: windowed / full screen          F12: screenshot
  F7: hide or show the HUD

IF SOMETHING GOES WRONG
  - "not the supported version": only the North American release (version 1)
    works, because BMX After Dark is built from that exact program.
  - Settings live in bmxafterdark.ini next to bmx_after_dark.exe; delete it
    to go back to the defaults.
  - Everything stays in this folder: saved games in "saves", the extra levels
    and music in "mods", and the Xbox's drives and caches in "data" (safe to
    delete; the game rebuilds it). The whole folder is portable. For a new
    version, unzip it over this folder.
  - To use a different copy of the game, delete the "game" folder and run
    the setup again.

LEGAL
  BMX After Dark is MIT-licensed open source (see the licenses folder). It is
  an independent fan project, not affiliated with the rights holders of
  BMX XXX, Aggressive Inline or Dave Mirra Freestyle BMX 2, or with
  Microsoft. It contains no game data or music and works only with your own
  copies. Parts of the xboxrecomp toolkit compiled into it are LGPL-2.1 (from
  xemu); their source is available at https://github.com/sp00nznet/xboxrecomp
  and this project's patch at https://github.com/AsukaNeo/bmx-after-dark.
  msvcp140.dll, vcruntime140.dll and vcruntime140_1.dll are Microsoft's Visual
  C++ runtime, included unmodified.
