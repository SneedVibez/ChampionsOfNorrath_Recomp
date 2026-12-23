# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow
[Semantic Versioning](https://semver.org/). A release's section is the release notes' "What's new" and the launcher's.

## [Unreleased]

Nothing is released yet. What the port does so far, from your own USA disc (SLUS-20565):

### Added
- The game's EE code recompiled to C++ on BozoEngine, every Sony library answered natively, and the disc's sound
  modules (SDRDRV, LIBSD, HELLO) translated at build time and run natively: no emulated GS, VU or IOP hardware, nothing
  read from GS, GIF or VIF packets.
- The game in a window held to the PC's clock at 60 frames a second, through the start-up screens, character creation,
  cutscenes and into Kelethin; the game's random numbers seeded from the real-time clock.
- Textures decoded at run time from the disc image's `.TEX` files (all 650,820 decode): no texture pack to build.
- 3D drawn natively from the game's own data: level geometry lit by the level's lights, scenery models, characters with
  their equipment, character lighting and shadows, environment-mapped surfaces, water tiles, floor decals, glow halos,
  sky domes and the background layer.
- Effects drawn natively: particle sprites, line particles, face sprites, weapon trails, spark lines and web strands,
  heat haze, screen fades and flashes, the level's clear colour.
- 2D drawn natively: the game's sprites and font, menus, dialogs, the HUD, untextured boxes and the automap (full
  screen and corner), each tile with the row and turn the game gives it, with its fog of war, markers and icons.
- Movies decoded by BozoEngine and shown as the window's backdrop (not exercised yet).
- Save states: F5 saves, F7 loads and F6 picks the slot in the window; `--save-state`, `--load-state` and `--dump-ram`
  on the runners.
- Cheats: a Cheats tab in the settings window (F2) and the `CON_*` launch switches (invulnerable, the developers' pause
  menu, infinite mana, gold, experience, level warp).
- CoN Launcher (`con-launcher` on Linux): checks your disc image, builds the game from it on your PC
  (`scripts/con_build.py`, keeping the image as `game/disc.iso`), starts it, checks for updates and installs them; the
  build kit, release and update tools and the release workflow (a draft release on a `v*` tag only), none of them run
  yet for a release.
- `con-headless --drive`: a run stepped from a script (pad states, frames, memory, save states, calls of the game's
  own functions), its Python client and a reader of the game's state (objects, players, story flags, dialogs).
- Scripted gameplay checks for the Act I route to Gnomehub, two to four local players, all 63 warp destinations
  and selected quests in Acts II to V.
- CI: CoN's tests, the launcher and the release tools' tests on Linux and Windows, and every source of the game
  itself compiled on both (`con_compile_check`, against a stand-in for the code generated from the disc).

### Fixed
- Save points and portals no longer look see-through from a distance: they draw over the level, not before it.
- No more fog-coloured holes in Kelethin's far platforms: trees past the far end of the depth range are left out, as on
  the console, instead of drawing in front of everything.
- Fire glows draw behind the flames so the translucent glow no longer dims the bright centre.
- Levels run smoothly: the placements of a scenery model share one texture instead of each uploading its own.
- Timed controller presses release the same pad that received the input.
- The build accepts sound module paths with a Windows drive letter.
- Water levels no longer abort (the water simulation is stepped natively).
- Opening and closing the inventory fades to black and back, as on the console, instead of flashing the fog's colour.
- The camera's zoom blurs, and cutscenes go black between scenes while their textures load, as on the console; the HUD and
  map no longer flicker as a fade or a zoom starts and ends.
- The inventory's character shows: layer 0's 2D draws behind the 3D models.
- The inventory's item pictures, pointer and equipped-item tint draw as they should.
- The shaded bar behind a menu's choice no longer has two dark lines across it.
- The mana bar and the automap are as bright as on the console, and the map's markers no brighter.
- Text has clean outlines, without thin lines beside some letters.
- The game no longer stops at random while the automap is on screen ("native strcmp ... outside guest memory").
- A barrel's shadow no longer jumps from side to side near a torch. This is steadier than the original, which picks the
  strongest light anew every frame.
- A torch under a floor (the stairs down in the goblins' cave) no longer shows its glow through that floor. The
  original's drawing code lifts it out the same way.
- Each loading screen shows its own character, whole, rather than pieces of an earlier one.
- The automap has no thin dark lines where its tiles join.
- A fire half behind a wall no longer has a grey smear of that wall in its flame. The heat haze draws it there; the
  original's code does the same.
- Random maps load (the game's `sqrt` uses its software doubles).
- Saving works: the game takes any memory card descriptor but 0 as an error, and the first file now gets 0.
- Saves show the date and time they were made, newest first, instead of all 18 June 2001; the save menu no longer shows half
  of a title the console never draws.
- Sound effects: the reverb's echo and delay settings are kept for the echo and delay modes only, as the console's
  library does (BozoEngine 0.7.63, which the build now downloads).
- The music no longer skips a few milliseconds every 2.8 seconds or wavers in pitch: the disc is read while the game
  runs on, and the game's field lasts as long as its frame.

### Known issues
- Played by hand only in Act I's first levels, by one player; the sound has had no full listening check.
- The Windows build has been run on one Windows 11 PC only; a gamepad works there, display scaling is not checked.
- Movies are not exercised.
