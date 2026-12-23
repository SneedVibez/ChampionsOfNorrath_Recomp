# Changes to the local copy of ChampionsOfNorrath_Recomp

Base: upstream `master` at 8543204. Last updated 23 December 2026.

- The playable copy (`ChampionsOfNorrath_Recomp`) holds all of these code changes, uncommitted, on `master`. I checked that its source equals `all-fixes`; its README, changelog and one test are still upstream's. The branches' code and README merge without conflicts; `CHANGELOG.md` can conflict, because several branches add a line at the same spot (keep all the lines).
- Every branch is pushed to https://github.com/SneedVibez/ChampionsOfNorrath_Recomp. No pull request is open. The `all-fixes` branch has every fix merged, with a copy of these notes in `docs/sneed`. `_branches` is the git worktree I make them in.
- Each branch also has a docs commit for `CHANGELOG.md`, and for `README.md` where its status changes, covering only that fix.
- On 18 December the README's status was corrected: 60 frames a second in the window is marked as working (`fix/world-texture-dedup`, `fix/sound-timing`) and Windows 11 is listed as supported (`fix/windows-drive-paths`). Only documentation changed, so there is no new build.
- The drafts in `PR_DRAFTS.md` have a link for opening each pull request, in the order to open them.
- The program from before these fixes is `ChampionsOfNorrath_Recomp\build\release\norrath_before_fixes.exe`.

| # | Change | Branch | Commit |
|---|---|---|---|
| 1 | The build stops on Windows | `fix/windows-drive-paths` | c273e9e |
| 2 | Choppy gameplay | `fix/world-texture-dedup` | 517fa01 |
| 3 | Item pictures missing | `fix/inventory-icons` | a0b7ba2 |
| 4 | Striped inventory pointer | `fix/inventory-icons` | e68cf62 |
| 5 | Plain coloured boxes too bright | `fix/inventory-icons` | d2f8df7 |
| 6 | Character missing from the inventory | `fix/inventory-character` (on top of `fix/inventory-icons`) | 3a528fe |
| 7 | Saving fails, card reported removed or corrupted | `fix/memory-card-saves` | abd266c |
| 8 | Music skips every 2.8 seconds | `fix/sound-timing` | add85d9 |
| 9 | Music speed is uneven | `fix/sound-timing` | 372e4d2 |
| 10 | Far save points look see-through | `fix/object-draw-order` | 197cb79 |
| 11 | Wrong tiles on the map | `fix/automap-tiles` | b7ab857 |
| 12 | Fog-coloured holes in far platforms | `fix/far-depth` (on top of `fix/object-draw-order`) | 4848341 |
| 13 | Blue screen when the inventory opens | `fix/menu-fade` (on top of `fix/inventory-character`) | 7f741b8 |
| 14 | Two dark lines on the menu bar | `fix/menu-bar-lines` (on top of `fix/inventory-icons`) | 228eb81 |
| 15 | Inventory and level mixed on closing; flicker | `fix/menu-fade` (same branch as 13) | 1a621db |
| 16 | Mana bar and map too dim | `fix/hud-brightness` (on top of `fix/menu-fade` and `fix/automap-tiles`) | 56aea97 |
| 17 | Half a title in the save menu | `fix/save-menu` (on top of `fix/memory-card-saves`) | 2b4f791 |
| 18 | Every save dated 18 June 2001 | `fix/save-menu` (on top of `fix/memory-card-saves`) | 2b4f791 |
| 19 | Lines and square edges around letters | `fix/font-edges` (on top of `fix/inventory-icons`) | db7690b |
| 20 | Picture stuck on entering a shop | `fix/menu-fade` (caused by 15, fixed in the same branch) | ed52f6d |
| 21 | The game closes at random with the map on screen | `fix/automap-callbacks` | 619083c |
| 22 | A barrel's shadow flickers near a torch | `fix/barrel-shadow` | 9b19814 |
| 23 | A torch's glow shows through the floor at the cave stairs | `fix/glow-through-floor` | a40707c |
| 24 | Edges and wrong pieces on loading screens | `fix/loading-screen` (on top of `fix/inventory-icons`) | 93d5e20 |
| 25 | Thin dark lines across the map | `fix/automap-lines` (on top of `fix/hud-brightness`) | 27b733d |
| 26 | A fire half behind a wall has a grey smear in it | `fix/fire-behind-walls` (on top of `fix/glow-through-floor`) | 03fe325 |

**How I tested:** a checkpoint just after a new Barbarian arrives in Kelethin, on an RTX 2060, at the default settings. "GPU time" is the renderer's own figure per picture. Every branch also builds and passes the project's disc-free tests: 3 of 3 C++ tests, and 57 Python tests of which 3 skip themselves (they also skip on unchanged `master`).

**Not tested:** shops other than the first one in Kelethin, other item types, other classes, two-player, Linux. Of the other levels, only the start of Gnomehub was looked at.

---

## 1. The build stops on Windows

- **Symptom:** building from a disc image on Windows ends with `FileNotFoundError: 'D'`.
- **Cause:** `tools/con_irx_images.py` takes arguments such as `stem.json:libsd` and split them at the first colon. A Windows path has a colon of its own, so `D:/...` became the file `D`.
- **Fix:** only a trailing `:libsd` is treated as the marker; the rest is the path. Paths without a drive letter behave as before.
- **File:** `tools/con_irx_images.py`
- **Verified:** the build failed before and completes after; the game starts and reaches the title menu with sound.

## 2. Choppy gameplay

- **Symptom:** the game runs at full speed but shows about 24 pictures a second in the first hub.
- **Cause:** `con::world::drawModel` (`runtime/con_world.cpp`) decoded a separate copy of the texture for every placement of a scenery model (each tree), all under the same key. The renderer keeps one texture per key and uploads it again when it is handed a different copy. With many trees in view, a 1022x541 texture went to the graphics card again for nearly every tree, every picture. The original game uses one texture for all of them.
- **Fix:** `modelTexture` keeps one decoded copy per texture and blend setting, shared by all placements, and forgets them when the level changes or a save state loads.
- **File:** `runtime/con_world.cpp`
- **Verified:** same scene, same view:

| | Before | After |
|---|---|---|
| Pictures a second | about 24 | 60 |
| GPU time per picture | 38.8 to 39.4 ms | 1.1 to 1.5 ms |

  With change 6 included, a later run showed 1.8 to 2.1 ms, still at 60.
- **Ruled out:** render resolution (the same cost at 1.0, 0.5 and 0.25). Sharing the level-geometry textures the same way made no measurable difference, so I removed that part.
- The session first reported as choppy fell to about 8 pictures a second. Another game was using about half the graphics card then, which probably explains the rest.

## 3. Item pictures missing

- **Symptom:** the inventory grid shows coloured squares but no items.
- **Cause:** the game loads item pictures one by one and stores each as a chain of linked pieces: the header's normal data offset (+0x10) is 0 and +0x14 points to the first piece. `decodeLump` (`runtime/con_textures.cpp`) only read +0x10, failed, and nothing was drawn. `lumpKey` was also wrong for these: it sampled memory after the header, which is the next item's header, not the picture.
- **Fix:** `gatherChain` follows the chain and joins the pieces before decoding. It accepts a chain only if its total size equals the size in the header, so a half-loaded or broken one is refused. For these pictures the key covers the whole picture, because the game reuses the headers.
- **Files:** `runtime/con_textures.cpp`, `tests/con_textures_tests.cpp` (new test: joined, cut short, endless, changed pixels)
- **Verified:** all 8 item pictures in a memory dump add up exactly to their header's size. The axe and the four armour pieces now show.

## 4. Striped inventory pointer

- **Symptom:** a small striped, see-through sprite in the inventory.
- **Cause:** it is the pointer. The game's usual 2D calls use pictures stored as two half-height fields, which the port weaves together. `_textureDrawFloat` (0x16d978), which draws the pointer, uses the whole picture as stored. The port wove that one too, which scrambled its rows.
- **Fix:** `textureDrawFloat` in the port now asks for the picture as stored.
- **File:** `runtime/con_overlay.cpp`
- **Verified:** the stored pixels are a clean arrow, and the pointer now looks like that.

## 5. Plain coloured boxes too bright

- **Symptom:** solid bright green behind equipped items.
- **Cause:** the green is the game's own marker: a 25% tint of 0x008000. For a box without a texture, the PS2 uses the colour as given, so 0x80 is half brightness. The renderer's `drawOverlay` treats 0x80 as full brightness and ignores the `directColour` setting the port gave it, so the colour came out doubled.
- **Fix:** `rectangleDraw` halves the red, green and blue it passes to `drawOverlay`. Opacity was already right.
- **File:** `runtime/con_overlay.cpp`
- **Verified:** the tint is now a muted green. This affects every plain box in the 2D screens; the menu highlight on the memory card screen is dimmer as well.
- **Note for upstream:** it could be fixed in BozoEngine's `drawOverlay` instead, by honouring `directColour` there.

## 6. Character missing from the inventory

- **Symptom:** the arch on the right of the inventory is empty.
- **Cause:** the game draws in numbered layers: the arch is 2D at layer 0, the character a 3D model at layer 4 (`inventoryDrawPlayer`, 0x1ad198), so the character stands in front. The port drew all 3D first and then all 2D on top, so the arch covered the character.
- **Fix:** `con::overlay::submitBackground` draws layer 0's 2D at the start of the 3D frame. Screens with no 3D keep the old path. The port already handled layer-0 models this way.
- **Files:** `runtime/con_overlay.cpp`, `runtime/con_overlay.h`, `runtime/con_world.cpp`, `runtime/con_world.h`, `runtime/con_graphics.cpp`
- **Verified:** the character and pedestal show, wearing the equipped armour. The start-up, memory card and title screens and the hub look as before. Inventory: 60 pictures a second, about 0.8 ms GPU time.
- **Limit:** only layer 0 moves. 2D on layers 1 to 3 still goes over the 3D.

## 7. Saving fails

- **Symptom:** the game says the memory card was removed, or that data corruption was found, and saving fails.
- **Cause:** the game treats any result other than 0 from `sceMcOpen` as an error, and uses 0 as the file's number. BozoEngine counts files from 1, so every save stopped after creating an empty file. This was there from the start.
- **Fix:** an override of `sceMcOpen` (0x2e0f78) gives each file the lowest free number, from 0, then calls the engine's own function.
- **Files:** `runtime/con_memcard.cpp` and `runtime/con_memcard.h` (new), `runtime/con_overrides.cpp`
- **Verified:** both messages were reproduced with the old build. After the fix a save at a save point (731,592 bytes), a load after a restart and a second save over it all work. A card broken by the old build is repaired by the game's own prompt, but the old save on it was empty and cannot be recovered.
- **Limit:** tested with slot 1 and one character.

## 8. Music skips every 2.8 seconds

- **Symptom:** the music skips or warbles, about every 2.8 seconds.
- **Cause:** the music streams from the disc, 75 sectors at a time. The engine charged the whole read (29 ms) to the game's clock inside one frame, so the sound made on that clock leapt ahead, and about 135 samples that did not fit in real time were cut. On a PS2 the drive reads while the game runs on.
- **Fix:** the window build sets the engine's `timedCompletion` option, so a read finishes after the drive's time without holding up the game.
- **File:** `bozo/con_window.cpp`
- **Verified:** see the table under change 9.

## 9. Music speed is uneven

- **Symptom:** the pitch wavers slightly. I measured this; I can't hear it.
- **Cause:** frames last 1/60 s here, but the game waited for NTSC fields of 1/59.94 s. That made 48,048 samples a second for 48,000 played. With change 8 alone, the surplus was squeezed out of 38% of the frames and not the others.
- **Fix:** `matchField` (`runtime/con_graphics.cpp`) makes the field as long as the frame (1/60 s, or NTSC's on a 59.94 Hz display). `holdToRealTime` now corrects the clock in whole fields; smaller corrections could leave a frame missing its vblank after a stall.
- **File:** `runtime/con_graphics.cpp`
- **Verified (changes 8 and 9 together):**

| Standing in Kelethin | Before | After |
|---|---|---|
| Sound cuts | 39 in 141 s | 0 in 141 s |
| Frames squeezed | 11 (38% of frames with change 8 alone) | 0 |
| Samples made a second | 48,054 | 48,000 |
| Samples cut or squeezed out, loading Gnomehub | 35,475 | 8,492, during the load |

- **Cost:** loading Gnomehub spends about a second longer on the loading screen, because disc reads take their real time.
- **Limit:** the 59.94 Hz display case is not tested.

## 10. Far save points look see-through

- **Symptom:** from a distance a save point's pedestal is a flat shape in the fog's colour, with the floor missing behind it.
- **Cause:** objects like this are in draw layer 0. The port drew all of layer 0 before the level, as it must for the sky. But the level's pieces are in layer 0 too, and the game draws a layer last submitted first (`drawAddToList`, 0x15eb80): the sky, the level, then the objects. The pedestal's stone blends with what is behind it, so it took the empty background's colour, and its depth then kept the floor out.
- **Fix:** a layer-0 model goes behind the level only if it was submitted after the level's pieces (the sky). Otherwise it is drawn over them.
- **Files:** `runtime/con_characters.cpp`, `runtime/con_world.cpp`, `runtime/con_world.h`
- **Looks like a draw distance fault:** the floor under the pedestal is several level pieces, and only those drawn after it leave a hole. Walking closer, the column is cut off partway up, then fills in.
- **Verified:** at the player's own save state, and at five points on the way to the pedestal, it is whole in the new build. It was wrong in the build from before all these changes too. Start-up, menus, the load screen, the inventory, Kelethin and the start of Gnomehub look the same as before.

## 11. Wrong tiles on the map

- **Symptom:** the map, full screen and corner, is a jumble of broken pieces instead of an outline of the level.
- **Cause:** a map cell is two bytes. The game's VU1 program (0x334210) takes the tile's column and its turn from the first, and its row from the low four bits of the second, under the fog. The port had the row and the turn the wrong way round.
- **Fix:** each is read from the byte it is in.
- **Files:** `runtime/con_automap.cpp`
- **Verified:** at two of the player's save states in Kelethin, full screen and corner, the map is a clean, joined outline. The same with the Widescreen option on, in a 4:3 window.

## 12. Fog-coloured holes in far platforms

- **Symptom:** on Kelethin's bridges, pieces of the far platforms at the top of the screen are missing, with the fog's colour in their place.
- **Cause:** the game's depth value falls to 0 about 1,845 units from the camera and is negative beyond. Kelethin's trees reach past 1,900. The game's VU1 programs end on a pass (0x31c360, 0x31d280) that keeps any triangle with a corner there from being drawn. The port left that pass out, and a negative depth wraps round to the nearest there is. So far trees, all fog at that distance, were drawn in front of the floor.
- **Fix:** triangles with a corner of negative depth are left out, for the level, the scenery and the water.
- **Files:** `runtime/con_world.cpp`
- **Verified:** at the player's own save state on the bridge every hole is filled, with the Widescreen option on as well (4:3 window). The player checked on a PS2 emulator that the holes are not in the original. Gnomehub's opening looks the same as before. No measurable cost in processor time.

## 13. Blue screen when the inventory opens

- **Symptom:** opening the inventory shows a plain blue screen for about half a second.
- **Cause:** two things were missing. The game starts its frames on black, not the fog's colour, while the inventory is open (`gameLoop`, 0x2cf048); the port always used the fog's colour. And the game lays each new frame over the last at a weight that climbs from 0 (`engineSetBlur`, `doSuperSample` at 0x18fe00), which is its fade; the port did not.
- **Made worse by change 8:** with disc reads taking their real time, the blue lasted about 30 frames instead of 5.
- **Fix:** frames start on the colour the game's loop picks, and the new frame is blended over the last at the game's weight.
- **Files:** `runtime/con_graphics.cpp`, `runtime/con_overlay.cpp`, `runtime/con_overlay.h`, `runtime/con_world.cpp`
- **Verified:** opening fades to black, then the inventory appears; closing fades through black to the game. That is how the player describes the original on a PS2 emulator. Start-up, the menus, Kelethin and Gnomehub's opening look the same as before.
- **Limit:** some cutscenes use the same blend at other strengths. Those scenes have not been looked at.

## 14. Two dark lines on the menu bar

- **Symptom:** the shaded bar behind the chosen item of the main menu has a dark line along it and another down it.
- **Cause:** the bar is made of pieces, each clipped to its part. In the display mode the game runs in, `textureDrawSuperColor` (0x16e860) stops one pixel short of the right and bottom edges it is given. The port drew that pixel too, so the pieces overlapped and the overlap was shaded twice.
- **Fix:** the edges are left out in that mode, and kept in the other, as the game does.
- **Files:** `runtime/con_overlay.cpp`
- **Verified:** both lines are gone on the main menu's items and on the options screen, and the rest of those screens is unchanged.

## 15. Inventory and level mixed on closing, and flicker

- **Symptom:** closing the inventory shows it and the level through each other, with the trees as flat cut-outs. The HUD and map flicker as the inventory opens and closes, and as the right stick zooms the camera.
- **Cause of the mixed picture:** the game empties its draw lists for nine frames while the level's textures are read back in (`drawListClear`, 0x15fa40). The port draws as the game queues, so it showed those frames, textures missing, blended with the inventory.
- **Cause of the flicker:** the same blend serves the camera's zoom (`doUserZoom`), so it starts and stops there too. As it did, the frame it held lacked the 2D and the fade's level, the 2D was brighter in one layer than in the other, and the window could show the 2D one refresh apart from its 3D.
- **Also:** the inventory's last frame has no character. The game shows each frame one step after it is built, so a PS2 never shows that one. The port did.
- **Fix:** what is queued before the lists are emptied is dropped; the held frame keeps its 2D and fade; both layers draw the 2D alike and are published together; the last inventory frame is held back.
- **Files:** `runtime/con_graphics.cpp`, `runtime/con_overlay.cpp`, `runtime/con_overlay.h`, `runtime/con_world.cpp`, `runtime/con_world.h`
- **Verified:** frame by frame at the player's bridge: closing fades to black, then in. During a zoom the player's panel used to jump (5.4, 10.0 and 8.5 on a scale of 255) and now never does by more than 2.6. Start-up is identical; the main menu looks right; the Widescreen option works (4:3 window); still 60 frames a second.
- **Changes cutscenes:** the game empties its lists at a change of scene too, so the picture is black for up to about a second while the next scene's textures load. Before, the old scene flashed after each fade to black. Seen in Gnomehub's opening.
- **Limit then:** the overlay could not draw 2D colours past their full value. Change 16 fixes that.

## 16. Mana bar and map too dim

- **Symptom:** the mana bar and the map are dimmer than in an emulator. The map's arrow is too pale.
- **Cause:** the PS2 multiplies a picture by a colour in which 0x80 means "as it is", so a higher one brightens it. The mana bar is given 0xac (1.34 times), the map's tiles 0xff (about twice) with up to nearly twice their opacity. The port stopped at 1.0. The arrow has no picture, so the PS2 takes its colour as it is; the port doubled it.
- **Fix:** what is past 0x80 is added in a second pass over the same shape. The map's tiles carry their extra colour and opacity in their own copy of the texture. The arrow's colour is halved first.
- **Files:** `runtime/con_overlay.cpp`, `runtime/con_automap.cpp`
- **Verified:** the mana bar's pixels are 1.34 times brighter, as the game asks (87, 116, 134 became 117, 156, 180). Start-up, the main menu and the inventory are pixel for pixel the same; in play only the bar and the map change.

## 17. Half a title in the save menu

- **Symptom:** the top half of "Save Game" shows above the list of saves. An emulator shows no title there.
- **Cause:** the game prints it after closing one batch of text and before opening the next (`fontStart`, 0x172bc8), which starts over. On the PS2 that text is lost. The port kept it.
- **Fix:** opening a batch drops what was left unfinished, as the game does.
- **File:** `runtime/con_overlay.cpp`
- **Verified:** the title is gone; the "Save Game" heading of the "Your game has been saved!" box still shows.

## 18. Every save dated 18 June 2001

- **Symptom:** every save is listed as 6/18/2001, 3:00am.
- **Cause:** the engine's memory card gives every file one fixed date. The game lists saves newest first, so their order meant nothing either. The engine also writes a save file out again when the game has only read it, so the files' own dates changed each time the list opened.
- **Fix:** in a played game a save has the date its file was written, in the PS2's Japanese time, which the game turns back into local time. A file only read keeps its date. The date a save was first made stays the fixed one, because the game recognises its quick-load save (the `*`) by it.
- **File:** `runtime/con_memcard.cpp`
- **Verified:** a save file dated 16 December 2026, 11:29 is listed as 12/16/2026 11:29am, and still is after opening the list again. A new save is listed first with the right time and the `*`, and the older one is unchanged. Scripted test runs keep the fixed date.
- **Limit:** a save made before this fix shows the last time the old version opened it, which may be later than when it was made.

## 19. Lines and square edges around letters

- **Symptom:** thin dark lines beside some letters and outlines cut off square, clearest on the save, load and memory card menus.
- **Cause:** a font's letters are side by side in one picture. The PS2 draws them one texel to a pixel. The port draws them larger and smoothed, so each letter's edge took in some of the next one, and then stopped dead.
- **Fix:** letters are drawn from a copy of the font with a clear margin round each.
- **File:** `runtime/con_overlay.cpp`
- **Verified:** up close on the memory card list, the save list and the goblin counter; the inventory's small text and the button icons look right, also at 1920 x 1440. Still 60 frames a second.
- **The dark outline itself stays:** it is painted into the font, one pixel wide. Drawing the memory card list with the PS2's own arithmetic gives the same outline.

## 20. Picture stuck on entering a shop

- **Symptom:** after "Enter Shop" the picture stays on the shopkeeper for good. The game itself runs on behind it.
- **Cause:** change 15, so this was never in the original port. It keeps the inventory's unfinished last frame from showing, and knew that frame by two values: the inventory's "open" flag and its state 2, "closing". A shop sets the same flag and uses state 2 for its whole menu, so the old picture was held as long as the shop was open.
- **Fix:** the shop's own flag is checked too. Leaving a shop has a half-drawn last frame of its own, which is now held back the same way, for that one frame.
- **File:** `runtime/con_world.cpp`
- **Verified:** from the player's own save, made 90 seconds before: the shop opens, sells, buys, refuses what is too dear, closes and opens again. The inventory opens and closes as before. Still 60 frames a second.

## 21. The game closes at random with the map on screen

- **Symptom:** the game closed as the forest cutscene was about to start (Lesser Faydark, 17 December). The log ends with `native strcmp: an access to 0x44b678fc outside guest memory`.
- **Cause:** this is in the original port. To place the dots on the corner map, the port asks the game's own code about each character nearby. When one of the PS2's timers came due during such a question, the engine paused that code partway, to run on later. The map code then put two registers back as if the answer were complete, so the game ran on with the wrong values. It can happen anywhere the map is shown; more characters nearby means more questions.
- **Fix:** each question runs on registers of its own and always to its end, the way the engine's documentation says to.
- **File:** `runtime/con_automap.cpp`
- **Verified:** from the player's own save. Before, 1 of 20 timed arrivals in the forest crashed, as did both the original port and the fixed versions from one fixed starting point. After, 50 of 50 got through, and so did the one that crashed. The cutscene plays to its end (about two minutes) with all its characters, and the level was played on past the goblin leader into the cave.

## 22. A barrel's shadow flickers near a torch

- **Symptom:** a barrel's shadow flickers near a torch.
- **Cause:** a barrel gets one shadow, from the strongest light on it (`modelDrawShadow`, 0x169848), chosen again every frame. A torch's reach and place waver with its flame (`Torch::msg_run`). Where the torch is about as strong as the level's own light, the choice goes back and forth and the shadow jumps between two places. This is the game's own code, so the original should do it too; I have not seen it on a PS2 or an emulator.
- **Fix:** the port keeps a barrel's shadow on the light that is strongest on average over about two seconds, and changes only for one that is clearly stronger. Characters and chests, which get a shadow from each light, are unchanged.
- **Files:** `runtime/con_shadows.cpp`, `runtime/con_shadows.h`, `runtime/con_state.cpp`
- **Verified:** at a barrel beside a torch in the goblin cave, the game's own choice changed 449 times in 100 seconds; the new rule, run over the same light readings, changes once. Pictures over 40 seconds show the shadow jumping before and holding still after.
- **Differs from the original on purpose:** this is a steadier picture, not a correction.

## 23. A torch's glow shows through the floor at the cave stairs

- **Symptom:** at the stairs down to the next level in the goblin cave, a yellow blob of torch light shows on top of the floor beside the stairwell.
- **Cause:** a torch hangs inside the stairwell, 17 units below the floor. The game draws every torch's glow 25 units nearer the camera than the torch is (`msg_draw__5Torch`, 0x230030, and `drawSingleParticles`, 0x1820f8), so that the wall it hangs on does not cut the glow. Here that lifts the glow out through the floor. This is the game's own code and the port does the same sums, so the original should show it too; I have not seen it on a PS2 or an emulator.
- **Fix:** before drawing a glow, the port checks whether the level's floor or walls cover the light from the camera close by. If they do, the glow stays where the light is, and the floor hides it. All other glows are drawn as before.
- **Files:** `runtime/con_particles.cpp`, `runtime/con_world.cpp`, `runtime/con_world.h`
- **Verified:** pictures of the stairs from four places, nine moments each: the blob is there before and gone after, and nothing else in the picture changes. In 13 other places (the caves, the forest and Kelethin) with glows on screen or near it, only one more glow is affected, a torch behind a wall, and the picture there is the same.
- **Left as it is:** a few tiny sparks still rise out of the floor there. They are the flame's own embers, drawn at their true place.
- **Differs from the original on purpose:** this hides something the original's code draws.

## 24. Edges and wrong pieces on loading screens

- **Symptom:** loading screens show hard vertical edges through the character: a strip where its two halves overlap or leave a gap, or a half missing.
- **Cause:** `coreStartLoadingScreen` (0x2cdb80) picks one of five characters at random, draws its pictures once, keeps copies of their headers in fixed places and frees the pictures. On the PS2 they stay in video memory. The port went back to the freed memory for them, and told pictures apart in a way that does not change from one loading screen to the next. So it drew an earlier character spaced for the new one's width, or found the second half already overwritten.
- **Fix:** the port keeps the pictures when the game first draws them, and the loading screen uses those.
- **Files:** `runtime/con_overlay.cpp`
- **Verified:** ten runs of two level changes in a row, with the old and new build. Old: in five runs the second screen repeats the first character with a gap between its halves, and in two others the archer is cut off at a vertical edge. New: every screen shows one whole character, with no edges.
- **Left as it is:** the characters look soft because the disc's pictures are small (each half is 160 to 205 pixels wide) and the game stretches them to twice their width.

## 25. Thin dark lines across the map

- **Symptom:** the map has thin dark lines, some broken into dashes, along the edges of the squares it is made of.
- **Cause:** the map's tiles, 10 x 10 pixels each, lie side by side in one picture. The port draws them enlarged and smoothed, so the edge of each tile took in some of the tile beside it in the picture. Where that one is empty (clear, and nearly black), the edge came out dark.
- **Fix:** the tiles are drawn from a copy of the picture in which each has a margin that repeats its own edge.
- **File:** `runtime/con_automap.cpp`
- **Verified:** the full-screen map in the goblin cave, same place and same frame, with the old and new build: the lines are there before and gone after, and the map's shape and brightness look the same.

## 26. A fire half behind a wall has a grey smear in it

- **Symptom:** where a wall hides part of a burning brazier, the flame has a grey smear along the wall, and sometimes a dark piece of the bowl's rim beside it.
- **Cause of the smear:** the heat haze over a fire (`drawDistortionParticles`, 0x181758) draws back small patches of the frame taken from a slightly different spot. Next to the wall that spot is the wall itself, so its dark stone was drawn into the flame. The port takes the patches the way the game's code does, so the original should show it too; I have not seen it on a PS2 or an emulator.
- **Cause of the dark rim:** `fix/glow-through-floor`. It keeps a glow at the light's own distance when the level covers the light, and it counted walls as well as floors. The brazier's bowl then cut the glow.
- **Fix:** a patch of haze is left out when the part of the frame it comes from shows a piece of the level standing before the fire. The glow check counts only floors and ceilings.
- **Files:** `runtime/con_particles.cpp`, `runtime/con_world.cpp`, `runtime/con_world.h`
- **Verified:** pictures at a brazier behind a wall in the goblin cave, with the camera turning around it: the smear and the dark rim are gone. The stairs from four places, four moments each: the torch's glow still does not come through the floor. The shimmer over two open fires is the same, pixel for pixel, in four pictures. The check took 0.3 to 0.5 ms a picture on average and 1.6 ms at most.
- **Left as it is:** the wall still cuts the flame with a sharp edge, as the game draws it. Characters and objects in front of a fire can still be smeared into it; only the level's own walls and floors are checked.
- **Differs from the original on purpose:** this hides something the original's code draws.

---

## Known issues

Found but not fixed:
- **Fading objects:** the game gives some creatures (its `Critter` and `Wraith` classes) a fade value through `modelSetFade`. The port's drawing does not read it, so they may appear at full strength where the original fades them. Found in the code, not yet seen in play.
- **Order within a layer:** the port draws the models of a layer first submitted first, the game last submitted first. It matters only where see-through models overlap. No visible fault found yet.
- **Loading:** some sound is still cut while a level loads.
- **2D on layers 1 to 3** goes over the 3D even where the game puts it behind (see change 6).

Not bugs:
- The soft dark bands across Kelethin's planks are painted into the disc's own floor textures.
- **A second shadow near a torch:** the game's own code gives a character a shadow from each of the three nearest lights, and one from the level's light.
- **Blurry items on the floor:** the game has separate, simpler models for things lying on the floor (`pickup_leather_body`, `claymore1` and so on, in `EQUIPMNT.LMP`), with textures 128 pixels wide or less. The port draws them as they are. The full-sized versions worn and held by characters are also on the disc (`EQCACHE.DAT` for armour, `WCACHE.DAT` for weapons), up to about 510 x 470 pixels. Their textures are laid out differently, so the model has to be swapped together with its texture. On the backlog, not done in the port; `ground_items_compare.png` shows both.

Confirmed by the player on 16 December 2026: the far save point (change 10) looks right, the music (changes 8 and 9) sounds OK so far, and a controller works on Windows. They also compared with a PS2 emulator for changes 12 and 13.

Still needs the player: a look at changes 11 to 19 in play. Changes 16 and 17 come from their emulator pictures of the save point and the save menu; the fog, lanterns and overall brightness were compared by description only, not pixel by pixel.

---

## Screenshots

On my PC, not in this repository, in `D:\Champions project\screenshots`:
- `inventory_1_before.png`: before changes 3 to 6
- `inventory_2_after_armour.png`, `inventory_3_after_weapons_empty_arch.png`: after changes 3 to 5
- `inventory_4_after_character.png`: after change 6
- `hub_after_speed_fix.png`: the hub after change 2
- `save_1_before.png`, `save_2_after.png`: change 7
- `far_pedestal_1_before.png`, `far_pedestal_2_after.png`: change 10 (top right corner)
- `pedestal_cut_off_1_before.png`, `pedestal_cut_off_2_after.png`: change 10, as in the player's screenshot
- `map_1_before.png`, `map_2_after.png`: change 11
- `bridge_1_before.png`, `bridge_2_after.png`: change 12
- `menu_fade_1_before.png`, `menu_fade_2_after.png`: change 13, opening the inventory, left to right
- `menu_close_1_before.png`, `menu_close_2_after.png`: change 15, closing the inventory, left to right
- `zoom_1_before.png`, `zoom_2_after.png`: change 15, the map during a zoom, left to right
- `menu_lines_1_before.png`, `menu_lines_2_after.png`: change 14, behind "Start New Game"
- `walkway_in_game.png`, `walkway_panels_from_disc.png`: the painted bands, in the game and on the disc
- `pcsx2_compare_port.png`, `pcsx2_compare_savemenu_port.png`: the port at the same places as the player's two emulator pictures
- `map_brightness_1_before.png`, `map_brightness_2_after.png`: change 16
- `savemenu_1_before.png`: before changes 17 to 19
- `memcard_slots_1_before.png`, `memcard_slots_2_after.png`, `memcard_slots_3_compare_ps2.png`: change 19, the memory card list
- `lettering_1_before.png`, `lettering_2_after.png`: change 19, enlarged
- `shop_1_before.png`, `shop_2_after.png`: change 20
- `forest_cutscene_after.png`: change 21, the cutscene from start to near its end
- `barrel_shadow_1_before.png`, `barrel_shadow_2_after.png`: change 22, the same barrel at six moments each
- `torch_floor_1_before.png`, `torch_floor_2_after.png`: change 23, the stairs in the goblin cave
- `loading_screen_1_before.png`, `loading_screen_2_after.png`: change 24, the same loading screen before and after
- `map_lines_1_before.png`, `map_lines_2_after.png`: change 25, the map in the goblin cave, enlarged
- `fire_wall_1_before.png`, `fire_wall_2_after.png`, `fire_wall_compare.png`: change 26, a brazier behind a wall in the goblin cave, enlarged
