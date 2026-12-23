# Pull request drafts (not opened)

Target: TheBozos/ChampionsOfNorrath_Recomp, `master`. Updated 23 December 2026.

## Opening them

Each link opens GitHub's new pull request form. Paste the title and description from the matching section below. A branch with something under "After" also shows those branches' commits until they are merged, so open it once they are in.

Merged in this order, the code and `README.md` have no conflicts. `CHANGELOG.md` does from number 10 on, because several branches add a line at the same spot: keep all the lines.

| Order | Branch | After | Link |
|---|---|---|---|
| 1 | `fix/windows-drive-paths` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/windows-drive-paths?expand=1) |
| 2 | `fix/world-texture-dedup` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/world-texture-dedup?expand=1) |
| 3 | `fix/sound-timing` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/sound-timing?expand=1) |
| 4 | `fix/automap-callbacks` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/automap-callbacks?expand=1) |
| 5 | `fix/automap-tiles` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/automap-tiles?expand=1) |
| 6 | `fix/object-draw-order` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/object-draw-order?expand=1) |
| 7 | `fix/far-depth` | `fix/object-draw-order` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/far-depth?expand=1) |
| 8 | `fix/memory-card-saves` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/memory-card-saves?expand=1) |
| 9 | `fix/save-menu` | `fix/memory-card-saves` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/save-menu?expand=1) |
| 10 | `fix/inventory-icons` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/inventory-icons?expand=1) |
| 11 | `fix/menu-bar-lines` | `fix/inventory-icons` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/menu-bar-lines?expand=1) |
| 12 | `fix/font-edges` | `fix/inventory-icons` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/font-edges?expand=1) |
| 13 | `fix/inventory-character` | `fix/inventory-icons` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/inventory-character?expand=1) |
| 14 | `fix/menu-fade` | `fix/inventory-character` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/menu-fade?expand=1) |
| 15 | `fix/hud-brightness` | `fix/menu-fade`, `fix/automap-tiles` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/hud-brightness?expand=1) |
| 16 | `fix/barrel-shadow` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/barrel-shadow?expand=1) |
| 17 | `fix/glow-through-floor` |  | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/glow-through-floor?expand=1) |
| 18 | `fix/loading-screen` | `fix/inventory-icons` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/loading-screen?expand=1) |
| 19 | `fix/automap-lines` | `fix/hud-brightness` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/automap-lines?expand=1) |
| 20 | `fix/fire-behind-walls` | `fix/glow-through-floor` | [open](https://github.com/TheBozos/ChampionsOfNorrath_Recomp/compare/master...SneedVibez:ChampionsOfNorrath_Recomp:fix/fire-behind-walls?expand=1) |

---

## fix/windows-drive-paths

**Title:** Accept IOP module paths with a Windows drive letter

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** building from a disc image on Windows ends with `FileNotFoundError: 'D'`.
- **Cause:** `tools/con_irx_images.py` takes arguments such as `stem.json:libsd` and split them at the first colon. A Windows path has a colon of its own, so `D:/...` became the file `D`.
- **Fix:** only a trailing `:libsd` is treated as the marker; the rest is the path. Paths without a drive letter behave as before.
- **File:** `tools/con_irx_images.py`
- **Verified:** the build failed before and completes after; the game starts and reaches the title menu with sound.

**Docs:** `README.md` lists Windows 11 as built and run, in the status table and the requirements; `CHANGELOG.md` gets the fix and updated known issues.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/world-texture-dedup

**Title:** Share one texture between the placements of a scenery model

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** the game runs at full speed but shows about 24 pictures a second in the first hub.
- **Cause:** `con::world::drawModel` (`runtime/con_world.cpp`) decoded a separate copy of the texture for every placement of a scenery model (each tree), all under the same key. The renderer keeps one texture per key and uploads it again when it is handed a different copy. With many trees in view, a 1022x541 texture went to the graphics card again for nearly every tree, every picture. The original game uses one texture for all of them.
- **Fix:** `modelTexture` keeps one decoded copy per texture and blend setting, shared by all placements, and forgets them when the level changes or a save state loads.
- **File:** `runtime/con_world.cpp`
- **Verified:** same scene, same view:

| | Before | After |
|---|---|---|
| Pictures a second | about 24 | 60 |
| GPU time per picture | 38.8 to 39.4 ms | 1.1 to 1.5 ms |

- **Ruled out:** render resolution (the same cost at 1.0, 0.5 and 0.25). Sharing the level-geometry textures the same way made no measurable difference, so I removed that part.

**Docs:** `README.md` marks the window as working at 60 frames a second and played by hand in Act I's first levels; `CHANGELOG.md` gets a line.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/inventory-icons

**Title:** Fix the inventory's item pictures, pointer and tint

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

Three separate 2D fixes, one commit each.

### Item pictures missing
- **Symptom:** the inventory grid shows coloured squares but no items.
- **Cause:** the game loads item pictures one by one and stores each as a chain of linked pieces: the header's normal data offset (+0x10) is 0 and +0x14 points to the first piece. `decodeLump` (`runtime/con_textures.cpp`) only read +0x10, failed, and nothing was drawn. `lumpKey` was also wrong for these: it sampled memory after the header, which is the next item's header, not the picture.
- **Fix:** `gatherChain` follows the chain and joins the pieces before decoding. It accepts a chain only if its total size equals the size in the header, so a half-loaded or broken one is refused. For these pictures the key covers the whole picture, because the game reuses the headers.
- **Files:** `runtime/con_textures.cpp`, `tests/con_textures_tests.cpp` (new test: joined, cut short, endless, changed pixels)
- **Verified:** all 8 item pictures in a memory dump add up exactly to their header's size. The axe and the four armour pieces now show.

### Striped inventory pointer
- **Symptom:** a small striped, see-through sprite in the inventory.
- **Cause:** it is the pointer. The game's usual 2D calls use pictures stored as two half-height fields, which the port weaves together. `_textureDrawFloat` (0x16d978), which draws the pointer, uses the whole picture as stored. The port wove that one too, which scrambled its rows.
- **Fix:** `textureDrawFloat` in the port now asks for the picture as stored.
- **File:** `runtime/con_overlay.cpp`
- **Verified:** the stored pixels are a clean arrow, and the pointer now looks like that.

### Plain coloured boxes too bright
- **Symptom:** solid bright green behind equipped items.
- **Cause:** the green is the game's own marker: a 25% tint of 0x008000. For a box without a texture, the PS2 uses the colour as given, so 0x80 is half brightness. The renderer's `drawOverlay` treats 0x80 as full brightness and ignores the `directColour` setting the port gave it, so the colour came out doubled.
- **Fix:** `rectangleDraw` halves the red, green and blue it passes to `drawOverlay`. Opacity was already right.
- **File:** `runtime/con_overlay.cpp`
- **Verified:** the tint is now a muted green. This affects every plain box in the 2D screens; the menu highlight on the memory card screen is dimmer as well.
- **Alternative:** it could be fixed in BozoEngine's `drawOverlay` instead, by honouring `directColour` there.

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/inventory-character

**Title:** Draw layer 0 of the 2D behind the 3D models

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

**Comes after:** `fix/inventory-icons`; this branch contains it.

- **Symptom:** the arch on the right of the inventory is empty.
- **Cause:** the game draws in numbered layers: the arch is 2D at layer 0, the character a 3D model at layer 4 (`inventoryDrawPlayer`, 0x1ad198), so the character stands in front. The port drew all 3D first and then all 2D on top, so the arch covered the character.
- **Fix:** `con::overlay::submitBackground` draws layer 0's 2D at the start of the 3D frame. Screens with no 3D keep the old path. The port already handled layer-0 models this way.
- **Files:** `runtime/con_overlay.cpp`, `runtime/con_overlay.h`, `runtime/con_world.cpp`, `runtime/con_world.h`, `runtime/con_graphics.cpp`
- **Verified:** the character and pedestal show, wearing the equipped armour. The start-up, memory card and title screens and the hub look as before. Inventory: 60 pictures a second, about 0.8 ms GPU time.
- **Limit:** only layer 0 moves. 2D on layers 1 to 3 still goes over the 3D.

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/memory-card-saves

**Title:** Give memory card files the lowest free descriptor, from 0

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** the game says the memory card was removed, or that data corruption was found, and saving fails.
- **Cause:** the game treats any result other than 0 from `sceMcOpen` as an error, and uses 0 as the file's number. BozoEngine counts files from 1, so every save stopped after creating an empty file. This was there from the start.
- **Fix:** an override of `sceMcOpen` (0x2e0f78) gives each file the lowest free number, from 0, then calls the engine's own function.
- **Files:** `runtime/con_memcard.cpp` and `runtime/con_memcard.h` (new), `runtime/con_overrides.cpp`
- **Verified:** both messages were reproduced with the old build. After the fix a save at a save point (731,592 bytes), a load after a restart and a second save over it all work. A card broken by the old build is repaired by the game's own prompt, but the old save on it was empty and cannot be recovered.
- **Limit:** tested with slot 1 and one character.

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/sound-timing

**Title:** Keep the sound in step with real time

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

Two fixes, one commit each.

### Music skips every 2.8 seconds
- **Symptom:** the music skips or warbles, about every 2.8 seconds.
- **Cause:** the music streams from the disc, 75 sectors at a time. The engine charged the whole read (29 ms) to the game's clock inside one frame, so the sound made on that clock leapt ahead, and about 135 samples that did not fit in real time were cut. On a PS2 the drive reads while the game runs on.
- **Fix:** the window build sets the engine's `timedCompletion` option, so a read finishes after the drive's time without holding up the game.
- **File:** `bozo/con_window.cpp`

### Music speed is uneven
- **Symptom:** the pitch wavers slightly. I measured this; I can't hear it.
- **Cause:** frames last 1/60 s here, but the game waited for NTSC fields of 1/59.94 s. That made 48,048 samples a second for 48,000 played. With only the first fix in, the surplus was squeezed out of 38% of the frames and not the others.
- **Fix:** `matchField` (`runtime/con_graphics.cpp`) makes the field as long as the frame (1/60 s, or NTSC's on a 59.94 Hz display). `holdToRealTime` now corrects the clock in whole fields; smaller corrections could leave a frame missing its vblank after a stall.
- **File:** `runtime/con_graphics.cpp`

### Measured, both together

| Standing in Kelethin | Before | After |
|---|---|---|
| Sound cuts | 39 in 141 s | 0 in 141 s |
| Frames squeezed | 11 (38% of frames with only the first fix in) | 0 |
| Samples made a second | 48,054 | 48,000 |
| Samples cut or squeezed out, loading Gnomehub | 35,475 | 8,492, during the load |

- **Cost:** loading Gnomehub spends about a second longer on the loading screen, because disc reads take their real time.
- **Limit:** the 59.94 Hz display case is not tested.

**Docs:** `README.md` marks the window held to real time as working and updates the sound and frame loop rows; `CHANGELOG.md` gets a line.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/object-draw-order

**Title:** Draw the objects of layer 0 over the level

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** from a distance a save point's pedestal is a flat shape in the fog's colour, with the floor missing behind it.
- **Cause:** objects like this are in draw layer 0. The port drew all of layer 0 before the level, as it must for the sky. But the level's pieces are in layer 0 too, and the game draws a layer last submitted first (`drawAddToList`, 0x15eb80): the sky, the level, then the objects. The pedestal's stone blends with what is behind it, so it took the empty background's colour, and its depth then kept the floor out.
- **Fix:** a layer-0 model goes behind the level only if it was submitted after the level's pieces (the sky). Otherwise it is drawn over them.
- **Files:** `runtime/con_characters.cpp`, `runtime/con_world.cpp`, `runtime/con_world.h`
- **Verified:** at the player's own save state the pedestal is solid stone. Start-up, menus, the load screen, the inventory, Kelethin and the start of Gnomehub look the same as before.

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/automap-tiles

**Title:** Read the automap's tiles as the game does

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** the map, full screen and corner, is a jumble of broken pieces instead of an outline of the level.
- **Cause:** a map cell is two bytes. The game's VU1 program (0x334210) takes the tile's column and its turn from the first, and its row from the low four bits of the second, under the fog. The port had the row and the turn the wrong way round.
- **Fix:** each is read from the byte it is in.
- **Files:** `runtime/con_automap.cpp`
- **Verified:** at two of the player's save states in Kelethin, full screen and corner, the map is a clean, joined outline. The same with the Widescreen option on, in a 4:3 window.

**Docs:** adds to the matching line in `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/far-depth

**Title:** Leave out what lies past the far end of the depth range

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** on Kelethin's bridges, pieces of the far platforms at the top of the screen are missing, with the fog's colour in their place.
- **Cause:** the game's depth value falls to 0 about 1,845 units from the camera and is negative beyond. Kelethin's trees reach past 1,900. The game's VU1 programs end on a pass (0x31c360, 0x31d280) that keeps any triangle with a corner there from being drawn. The port left that pass out, and a negative depth wraps round to the nearest there is. So far trees, all fog at that distance, were drawn in front of the floor.
- **Fix:** triangles with a corner of negative depth are left out, for the level, the scenery and the water.
- **Files:** `runtime/con_world.cpp`
- **Verified:** at the player's own save state on the bridge every hole is filled, with the Widescreen option on as well (4:3 window). The player checked on a PS2 emulator that the holes are not in the original. Gnomehub's opening looks the same as before. No measurable cost in processor time.

**Comes after:** `fix/object-draw-order`; this branch contains it.

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/menu-fade

**Title:** Fade to black and back as the inventory opens and closes

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** opening the inventory shows a plain blue screen for about half a second.
- **Cause:** two things were missing. The game starts its frames on black, not the fog's colour, while the inventory is open (`gameLoop`, 0x2cf048); the port always used the fog's colour. And the game lays each new frame over the last at a weight that climbs from 0 (`engineSetBlur`, `doSuperSample` at 0x18fe00), which is its fade; the port did not.
- **Made longer by `fix/sound-timing`:** with disc reads taking their real time, the blue lasted about 30 frames instead of 5.
- **Fix:** frames start on the colour the game's loop picks, and the new frame is blended over the last at the game's weight.
- **Files:** `runtime/con_graphics.cpp`, `runtime/con_overlay.cpp`, `runtime/con_overlay.h`, `runtime/con_world.cpp`
- **Verified:** opening fades to black, then the inventory appears; closing fades through black to the game. That is how the player describes the original on a PS2 emulator. Start-up, the menus, Kelethin and Gnomehub's opening look the same as before.
- **Limit:** some cutscenes use the same blend at other strengths. Those scenes have not been looked at.

Closing the inventory, and the flicker (second commit):

- **Symptom:** closing the inventory shows it and the level through each other, with the trees as flat cut-outs. The HUD and map flicker as the inventory opens and closes, and as the right stick zooms the camera.
- **Cause of the mixed picture:** the game empties its draw lists for nine frames while the level's textures are read back in (`drawListClear`, 0x15fa40). The port draws as the game queues, so it showed those frames, textures missing, blended with the inventory.
- **Cause of the flicker:** the same blend serves the camera's zoom (`doUserZoom`), so it starts and stops there too. As it did, the frame it held lacked the 2D and the fade's level, the 2D was brighter in one layer than in the other, and the window could show the 2D one refresh apart from its 3D.
- **Also:** the inventory's last frame has no character. The game shows each frame one step after it is built, so a PS2 never shows that one. The port did.
- **Fix:** what is queued before the lists are emptied is dropped; the held frame keeps its 2D and fade; both layers draw the 2D alike and are published together; the last inventory frame is held back.
- **Files:** `runtime/con_graphics.cpp`, `runtime/con_overlay.cpp`, `runtime/con_overlay.h`, `runtime/con_world.cpp`, `runtime/con_world.h`
- **Verified:** frame by frame at the player's bridge: closing fades to black, then in. During a zoom the player's panel used to jump (5.4, 10.0 and 8.5 on a scale of 255) and now never does by more than 2.6. Start-up is identical; the main menu looks right; the Widescreen option works (4:3 window); still 60 frames a second.
- **Shops:** they share the inventory's flag and its closing state, so the held frame is told apart by the shop's own flag; opening, buying, selling and leaving checked in Kelethin.
- **Changes cutscenes:** the game empties its lists at a change of scene too, so the picture is black for up to about a second while the next scene's textures load. Before, the old scene flashed after each fade to black. Seen in Gnomehub's opening.
- **Limit:** the overlay cannot draw 2D colours past their full value, which the game uses for the map and the mana bar, so those may be dimmer than on a PS2.

**Comes after:** `fix/inventory-character`; this branch contains it.

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/menu-bar-lines

**Title:** Clip menu pieces to the edges the game does

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** the shaded bar behind the chosen item of the main menu has a dark line along it and another down it.
- **Cause:** the bar is made of pieces, each clipped to its part. In the display mode the game runs in, `textureDrawSuperColor` (0x16e860) stops one pixel short of the right and bottom edges it is given. The port drew that pixel too, so the pieces overlapped and the overlap was shaded twice.
- **Fix:** the edges are left out in that mode, and kept in the other, as the game does.
- **Files:** `runtime/con_overlay.cpp`
- **Verified:** both lines are gone on the main menu's items and on the options screen, and the rest of those screens is unchanged.

**Comes after:** `fix/inventory-icons`; this branch contains it.

**Docs:** adds a line to `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/hud-brightness

**Title:** Draw 2D colours past 0x80 as bright as the GS does

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** the mana bar and the map are dimmer than in an emulator. The map's arrow is too pale.
- **Cause:** the PS2 multiplies a picture by a colour in which 0x80 means "as it is", so a higher one brightens it. The mana bar is given 0xac (1.34 times), the map's tiles 0xff (about twice) with up to nearly twice their opacity. The port stopped at 1.0. The arrow has no picture, so the PS2 takes its colour as it is; the port doubled it.
- **Fix:** what is past 0x80 is added in a second pass over the same shape. The map's tiles carry their extra colour and opacity in their own copy of the texture. The arrow's colour is halved first.
- **Files:** `runtime/con_overlay.cpp`, `runtime/con_automap.cpp`
- **Verified:** the mana bar's pixels are 1.34 times brighter, as the game asks (87, 116, 134 became 117, 156, 180). Start-up, the main menu and the inventory are pixel for pixel the same; in play only the bar and the map change.

**Comes after:** `fix/menu-fade` and `fix/automap-tiles`; this branch contains them.

**Docs:** adds a line in `README.md` and one in `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/save-menu

**Title:** Give saves their real dates, and drop text the console never draws

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

### Half a title in the save menu

- **Symptom:** the top half of "Save Game" shows above the list of saves. An emulator shows no title there.
- **Cause:** the game prints it after closing one batch of text and before opening the next (`fontStart`, 0x172bc8), which starts over. On the PS2 that text is lost. The port kept it.
- **Fix:** opening a batch drops what was left unfinished, as the game does.
- **File:** `runtime/con_overlay.cpp`
- **Verified:** the title is gone; the "Save Game" heading of the "Your game has been saved!" box still shows.

### Every save dated 18 June 2001

- **Symptom:** every save is listed as 6/18/2001, 3:00am.
- **Cause:** the engine's memory card gives every file one fixed date. The game lists saves newest first, so their order meant nothing either. The engine also writes a save file out again when the game has only read it, so the files' own dates changed each time the list opened.
- **Fix:** in a played game a save has the date its file was written, in the PS2's Japanese time, which the game turns back into local time. A file only read keeps its date. The date a save was first made stays the fixed one, because the game recognises its quick-load save (the `*`) by it.
- **File:** `runtime/con_memcard.cpp`
- **Verified:** a save file dated 16 December 2026, 11:29 is listed as 12/16/2026 11:29am, and still is after opening the list again. A new save is listed first with the right time and the `*`, and the older one is unchanged. Scripted test runs keep the fixed date.
- **Limit:** a save made before this fix shows the last time the old version opened it, which may be later than when it was made.

**Comes after:** `fix/memory-card-saves`; this branch contains it.

**Docs:** adds a line in `README.md` and one in `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/font-edges

**Title:** Give each letter of a font a clear margin

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** thin dark lines beside some letters and outlines cut off square, clearest on the save, load and memory card menus.
- **Cause:** a font's letters are side by side in one picture. The PS2 draws them one texel to a pixel. The port draws them larger and smoothed, so each letter's edge took in some of the next one, and then stopped dead.
- **Fix:** letters are drawn from a copy of the font with a clear margin round each.
- **File:** `runtime/con_overlay.cpp`
- **Verified:** up close on the memory card list, the save list and the goblin counter; the inventory's small text and the button icons look right, also at 1920 x 1440. Still 60 frames a second.

**Comes after:** `fix/inventory-icons`; this branch contains it.

**Docs:** adds a line in `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/automap-callbacks

**Title:** Run the game's callbacks from the automap to their end

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** the game closed as the forest cutscene was about to start in Lesser Faydark. The log ends with `native strcmp: an access to 0x44b678fc outside guest memory`.
- **Cause:** To place the dots on the corner map, the port asks the game's own code about each character nearby. When one of the PS2's timers came due during such a question, the engine paused that code partway, to run on later. The map code then put two registers back as if the answer were complete, so the game ran on with the wrong values. It can happen anywhere the map is shown; more characters nearby means more questions.
- **Fix:** each question runs on registers of its own and always to its end, the way the engine's documentation says to.
- **File:** `runtime/con_automap.cpp`
- **Verified:** Before, 1 of 20 timed arrivals in the forest crashed. After, 50 of 50 got through, and so did the one that crashed. The cutscene plays to its end (about two minutes) with all its characters, and the level was played on past the goblin leader into the cave.

**Docs:** adds a line in `CHANGELOG.md`.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/barrel-shadow

**Title:** Keep a barrel's shadow on a steady light

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** a barrel's shadow flickers near a torch.
- **Cause:** a barrel gets one shadow, from the strongest light on it (`modelDrawShadow`, 0x169848), chosen again every frame. A torch's reach and place waver with its flame (`Torch::msg_run`). Where the torch is about as strong as the level's own light, the choice goes back and forth and the shadow jumps between two places. This is the game's own code, so the original should do it too; I have not seen it on a PS2 or an emulator.
- **Fix:** the port keeps a barrel's shadow on the light that is strongest on average over about two seconds, and changes only for one that is clearly stronger. Characters and chests, which get a shadow from each light, are unchanged.
- **Files:** `runtime/con_shadows.cpp`, `runtime/con_shadows.h`, `runtime/con_state.cpp`
- **Verified:** at a barrel beside a torch in the goblin cave, the game's own choice changed 449 times in 100 seconds; the new rule, run over the same light readings, changes once. Pictures over 40 seconds show the shadow jumping before and holding still after.

**Differs from the original on purpose.** If you would rather keep the game's own choice, close this one; nothing else depends on it.

**Docs:** adds a line in `CHANGELOG.md`; the README status does not change.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/glow-through-floor

**Title:** Keep a covered torch's glow behind the floor

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** at the stairs down to the next level in the goblin cave, a yellow blob of torch light shows on top of the floor beside the stairwell.
- **Cause:** a torch hangs inside the stairwell, 17 units below the floor. The game draws every torch's glow 25 units nearer the camera than the torch is (`msg_draw__5Torch`, 0x230030, and `drawSingleParticles`, 0x1820f8), so that the wall it hangs on does not cut the glow. Here that lifts the glow out through the floor. This is the game's own code and the port does the same sums, so the original should show it too; I have not seen it on a PS2 or an emulator.
- **Fix:** before drawing a glow, the port checks whether the level's floor or walls cover the light from the camera close by. If they do, the glow stays where the light is, and the floor hides it. All other glows are drawn as before.
- **Files:** `runtime/con_particles.cpp`, `runtime/con_world.cpp`, `runtime/con_world.h`
- **Verified:** pictures of the stairs from four places, nine moments each: the blob is there before and gone after, and nothing else in the picture changes. In 13 other places (the caves, the forest and Kelethin) with glows on screen or near it, only one more glow is affected, a torch behind a wall, and the picture there is the same.
- **Left as it is:** a few tiny sparks still rise out of the floor there. They are the flame's own embers, drawn at their true place.

**Differs from the original on purpose.** If you would rather keep the game's own drawing, close this one; nothing else depends on it.

**Docs:** adds a line in `CHANGELOG.md`; the README status does not change.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/loading-screen

**Title:** Keep the loading screen's pictures after their lump is freed

**Description:**

````markdown
<!-- claude-projects-attribution -->
_Requested by **sneed**_

- **Symptom:** loading screens show hard vertical edges through the character: a strip where its two halves overlap or leave a gap, or a half missing.
- **Cause:** `coreStartLoadingScreen` (0x2cdb80) picks one of five characters at random, draws its pictures once, keeps copies of their headers in fixed places and frees the pictures. On the PS2 they stay in video memory. The port went back to the freed memory for them, and told pictures apart in a way that does not change from one loading screen to the next. So it drew an earlier character spaced for the new one's width, or found the second half already overwritten.
- **Fix:** the port keeps the pictures when the game first draws them, and the loading screen uses those.
- **Files:** `runtime/con_overlay.cpp`
- **Verified:** ten runs of two level changes in a row, with the old and new build. Old: in five runs the second screen repeats the first character with a gap between its halves, and in two others the archer is cut off at a vertical edge. New: every screen shows one whole character, with no edges.
- **Left as it is:** the characters look soft because the disc's pictures are small (each half is 160 to 205 pixels wide) and the game stretches them to twice their width.

**Docs:** adds a line in `CHANGELOG.md`; the README status does not change.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/automap-lines

**Title:** Draw the automap without lines between its tiles

**Description:**

````markdown
<!-- claude-projects-attribution: {"github_login":"SneedVibez"} -->
_Requested by **sneed**_

- **Symptom:** the map has thin dark lines, some broken into dashes, along the edges of the squares it is made of.
- **Cause:** the map's tiles, 10 x 10 pixels each, lie side by side in one picture. The port draws them enlarged and smoothed, so the edge of each tile took in some of the tile beside it in the picture. Where that one is empty (clear, and nearly black), the edge came out dark.
- **Fix:** the tiles are drawn from a copy of the picture in which each has a margin that repeats its own edge.
- **File:** `runtime/con_automap.cpp`
- **Verified:** the full-screen map in the goblin cave, same place and same frame, with the old and new build: the lines are there before and gone after, and the map's shape and brightness look the same.

**Comes after:** `fix/hud-brightness`; this branch contains it.

**Docs:** adds a line in `CHANGELOG.md`; the README status does not change.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````

---

## fix/fire-behind-walls

**Title:** Keep a wall out of the fire behind it

**Description:**

````markdown
<!-- claude-projects-attribution: {"github_login":"SneedVibez"} -->
_Requested by **sneed**_

Builds on `fix/glow-through-floor`; open that one first.

- **Symptom:** where a wall hides part of a burning brazier, the flame has a grey smear along the wall, and sometimes a dark piece of the bowl's rim beside it.
- **Cause of the smear:** the heat haze over a fire (`drawDistortionParticles`, 0x181758) draws back small patches of the frame taken from a slightly different spot. Next to the wall that spot is the wall itself, so its dark stone was drawn into the flame. The port takes the patches the way the game's code does, so the original should show it too; I have not seen it on a PS2 or an emulator.
- **Cause of the dark rim:** `fix/glow-through-floor`. It keeps a glow at the light's own distance when the level covers the light, and it counted walls as well as floors. The brazier's bowl then cut the glow.
- **Fix:** a patch of haze is left out when the part of the frame it comes from shows a piece of the level standing before the fire. The glow check counts only floors and ceilings.
- **Files:** `runtime/con_particles.cpp`, `runtime/con_world.cpp`, `runtime/con_world.h`
- **Verified:** pictures at a brazier behind a wall in the goblin cave, with the camera turning around it: the smear and the dark rim are gone. The stairs from four places, four moments each: the torch's glow still does not come through the floor. The shimmer over two open fires is the same, pixel for pixel, in four pictures. The check took 0.3 to 0.5 ms a picture on average and 1.6 ms at most.
- **Left as it is:** the wall still cuts the flame with a sharp edge, as the game draws it. Characters and objects in front of a fire can still be smeared into it; only the level's own walls and floors are checked.

**The haze part differs from the original on purpose.**

**Docs:** adds a line in `CHANGELOG.md`; the README status does not change.

**Tests:** built on Windows 11 with MSYS2 UCRT64 (GCC 16.2.0) from the USA disc; the disc-free C++ and Python tests pass. The build and the tests ran on `all-fixes` with this merged; the branch by itself had its two changed files compiled. Not run on Linux.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
````
