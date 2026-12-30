# Changelog

What changed in each download. The [Releases](https://github.com/AsukaNeo/bmx-after-dark/releases)
page has the zips.

## 1.3.0 (2026-12-30)

- **New menus.** The title card is a list on a slanted panel with the logo on
  the right: Play, Update (when there is one), Settings, More Ports and Exit
  to Windows. The settings tabs run across the top, so LB and RB move left and
  right along them. The text fits itself to the window, and the settings are
  regrouped.
- Changes made in game are saved when you close the menu.
- Fixed the title card being skipped when Enter or A was still held from
  starting the game, and keys pressed quickly in the menus getting lost.
- The About tab shows every row again; the last ones had been cut off.
- **F10 and Back+Start open the settings from the title card** too, not only in
  play.
- **Starts on a clean Windows.** The Microsoft runtime files the game needs are
  now in the zip.
- Fixed a rare black screen or freeze at start-up, and sound that could clip
  when many voices played at once.
- A damaged disc image is now refused with a message, instead of leaving files
  out.
- Can be set up and updated by RecompLauncher. Started from there, the game
  leaves updates to it.
- On Intel graphics, a workaround for small light squares flickering on some
  surfaces. Not tested on an Intel card yet.

## 1.2.1 (2026-12-25)

- **Update button.** The title card shows when a newer release is out and can
  download and install it for you, keeping your settings. Settings > System >
  Updates: Notify (the default), Auto or Off. This version is the last one you
  need to fetch by hand.
- **Sharper HUD and menus** when the HUD upscaling setting is on: it now
  covers the HUD, menu and font textures in play, not only some of them.
- **Fewer hitches on Vulkan.** New effects are prepared on other CPU cores,
  and the ones you've met are remembered on your PC and prepared at the next
  start.
- **Sound filters follow the game.** The game's own low-pass and equalizer
  settings are applied.
- **Fixed a possible sound freeze** when a sound stopped at just the wrong
  moment, and made 3D sound take less CPU time.
- **Steadier long sessions.** The game's memory could run out of bookkeeping
  after tens of thousands of small allocations.
- Several smaller kernel and audio fixes from upstream toolkit work.

## 1.2.0 (2026-12-22)

- **HD textures.** The community HD texture packs made for the PS2 versions in
  PCSX2 now work as downloaded. Unpack a pack into its own folder under
  `texture_packs`, then switch it on in the Mods tab. Nothing needs
  converting. The *BMX XXX* pack covers the game's own levels, and the
  *Aggressive Inline* and *Dave Mirra Freestyle BMX 2* packs cover the levels
  imported from those games. Together they replace about 2,900 textures, and a
  texture without a clear match keeps its original look. The packs aren't
  included: the README links each one and credits its maker. The game ships
  `texture_maps.txt`, which says which pack image replaces each texture.
- **Logs for bug reports survive a restart.** Each start moves the previous
  `xbox_kernel.log` into `logs`, keeping the last 20.
- **The screen stays awake while you play.** Windows no longer blanks the
  screen or sleeps during pad-only play or long movies.
- Two toolkit fixes from upstream: files opened for reading are shared with
  other programs, and the audio thread runs at the highest priority.

## 1.1.1 (2026-12-21)

- **Smoother motion with frame generation off.** The game times each frame and
  moves the world by that amount. On a PC the frames woke a little late and
  unevenly, so each step was a slightly different size: turns and camera pans
  juddered, and the game ran about 2.5% fast. The game's frame timer now counts
  in whole sixtieths of a second, as on the console, so every frame steps the
  same amount.

## 1.1.0 (2026-12-21)

- **Gameplay tab** in the settings, like Famous Biker 2's and Aggro Royale's:
  - **Every soundtrack** (on by default): the songs you imported from
    Aggressive Inline and Dave Mirra 2 play in turn with BMX XXX's own. The
    game left them switched off.
  - **Shuffle**: the songs in a random order, each once before any repeats.
  - **Song titles** (on by default): the song and its artist in the corner
    for a few seconds when one starts.
  - **Hide HUD**, or **F7** as you ride, for clean screenshots. The pause
    menu still shows.
- **Artists filled in** for three Aggressive Inline songs (I'm a Cloud by Boy
  Hits Car; Monday Morning and Falling for You by Student Rick), and Paranoid
  is credited to Ozzy Osbourne, as Dave Mirra 2 credits it. Run the setup
  again to get them. "An Idea for a Movie" and "Track 13" still show no
  artist.

## 1.0.1

- **No more black screen after Movie Lot.** Going back to the level select
  from Movie Lot (Aggressive Inline) froze on a black screen
  ([#1](https://github.com/AsukaNeo/bmx-after-dark/issues/1)). Two engine
  bugs that only the imported levels trigger caused it: a lookup that could
  return a deleted object's data, and a fixed-size name copied into data too
  short to hold it. Both are fixed. Industrial's occasional crash as a ride
  starts hasn't come back in testing since, but its cause wasn't pinned down.
- **Museum and Zoo** from Aggressive Inline now work, so the setup adds
  them too: run it again to get them. That makes 19 imported levels.
- **About tab** lists AsukaNeo's newer ports, IronWing (GunValkyrie) and
  Swords to a Gunfight 2 (Unreal Championship 2).
- If the game ever restarts itself, the waiting copy no longer stays behind
  holding memory (a fix from Famous Biker 2).

## 1.0.0

- **Vulkan is the new default renderer.** It needs a little less of the CPU
  and GPU than Direct3D 11, which helps on lower-spec PCs. Direct3D 11 is
  still under Settings > Graphics > Renderer (`renderer=gpu` in the ini), and
  the game falls back to it if Vulkan won't start. An ini that already says
  `renderer=gpu` keeps Direct3D 11.
- **New menus.** The title screen is a row of buttons under the logo, and the
  settings are a sidebar of categories with a description of the selected
  setting beside it. Switches and sliders show their state at a glance, and
  the button prompts follow what you're holding: Xbox, PlayStation or the
  keyboard. All of AsukaNeo's ports now share this layout. The About tab
  links the other ports and the Ko-fi page.
- **PlayStation controllers.** A DualShock 4 or DualSense works on its own,
  by USB or Bluetooth, with rumble. "PlayStation pads" on the Controls tab is
  Auto by default: it ignores them while an Xbox pad is connected.
- **Master volume** on the System tab.
- **SMAA and FSR 1.** Anti-aliasing (Graphics tab) offers SMAA beside FXAA,
  and the window filter adds AMD's FSR 1 upscaler.
- **Render scale up to 8x** the Xbox resolution.
- **Sharper HUD and menus at high resolutions.** HUD and menu upscaling
  (Graphics tab) redraws the game's 2D art 2x or 4x larger with Super-xBR.
- **Brightness** on the Graphics tab, 50% to 150%.
- **Fewer first-time stutters.** Compiled shaders are kept in a
  `shadercache` folder, so an effect no longer hitches the first time it
  appears in later sessions.
- **Smoother frame generation**, with sharper edges and a steadier HUD.
- **Widescreen HUD** drawn as one centred 4:3 layout; goal text is no longer
  torn.
- **Extra levels:** imported Civic Center no longer freezes on the loading
  screen, and Dave Mirra 2's levels read their stage flags right and draw
  their decals blended.
- **Toolkit moved to xboxrecomp v0.19.0**, plus four fixes to how the game's
  code is translated (from apexJCL's fork), a guard against a rare sound
  freeze, and 16-bit surfaces cleared to the right colour.

## 0.9.0-beta (2026-12-03)

The first public build: the Hardcore Tour on all eight levels, widescreen,
free ride on any level, every movie and special mode unlocked, and optional
levels and music from *Aggressive Inline* and *Dave Mirra Freestyle BMX 2*.
