# Pull request drafts (not opened)

Target: TheBozos/ChampionsOfNorrath_Recomp, `master`.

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

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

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

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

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

Builds on `fix/inventory-icons` and should go in after it.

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

**Docs:** updates the matching status in `README.md` and adds a line to `CHANGELOG.md`.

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
- **Verified:** at the player's own save state the pedestal is solid stone. It was wrong in the build from before all these changes too. Start-up, menus, the load screen, the inventory, Kelethin and the start of Gnomehub look the same as before.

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
