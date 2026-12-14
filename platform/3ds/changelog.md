# Changelog

## December 14, 2026

### New

- 2D at 800 px on the 3D page: with the 3D slider down, the top screen shows the game at 800x240, twice the detail across. Raising the slider switches back to 3D. Screenshots taken in it are 800x480. Not on the original 2DS, whose screen can't.
- 3D depth now goes up to 300%.
- Stop 'n' Swop: the six mystery eggs and the Ice Key can be collected without the sandcastle codes, and Banjo-Tooie for the 3DS picks up the blue and pink eggs and the Ice Key from this game's save.
- A Models setting on the Game page: Low draws every character and object with its simplest model, near or far. It's on Low by default on an Old 3DS or 2DS.
- A Level cut-off setting on the Game page: scenery, characters and objects past the distance you pick aren't drawn, fading into the sky first, for more speed in wide open places. It's at 6000 by default on an Old 3DS or 2DS, and Off on a New 3DS.
- The game finds your ROM for you: if `BK.z64` is missing, it looks for the ROM under any name in the game's folder, `sdmc:/3ds/` and the SD card's root, and moves it into place. .v64 and .n64 ROMs are converted.
- If the ROM won't work, the touch screen says why: another version (such as US 1.1), an archive that needs extracting, or a damaged or patched file.

### Fixed

- Banjo's limbs glitching now and then with 60 interp., mostly when swimming or in the Talon Trot: it happened each time the game switched between his detailed and simple models. He's now always the detailed one, unless Models is set to Low.
- Grey specks on the edges of some letters in dialogue and menus.
- Mumbo's photos in the 100% ending: the lower half of each photo, and the hand holding it, were missing.
- In 3D, pieces of the level missing at one eye's edge, most of all at a high 3D depth.
- White puzzle pieces in the transitions after looking at Mumbo's photos or playing the picture puzzles.
- In 3D, the sun's lens flare hanging far out of the screen: it's now flat, at the screen's depth.
- The game freezing for several seconds at a save when the SD card is slow.
- The screens' brightness goes back to the system's level when you quit, if you'd set it in the game.

## November 12, 2026

### New

- French translation, picked with the Language setting on the Mods page: the PAL release's French text (Bardakoff French by Lorsoen), accents included.
- The release also has the .3dsx on its own, `BanjoRecomp.3dsx`, so the Homebrew Launcher version updates without the zip: put it in `sdmc:/3ds/BanjoRecomp/` over the old one.
- The CIA keeps one name from build to build, `BanjoRecompiled3D-3ds.cia`, so its download link and QR code no longer change.

## November 11, 2026

### New

- The HUD now starts on the touch screen, over a darkened jiggy-puzzle background, with the jiggy and Mumbo token totals lined up with the notes and eggs, and the honeycombs and air side by side. If you've already played, your settings keep the HUD where it was: switch it on the Game page.
- The touch-screen HUD takes less work to draw: only the part that changed is redrawn, its text and background are drawn by the GPU, and the in-between frames at 60 fps skip it.
- Screenshots are numbered and never overwrite each other, and the "saved" message clears itself after 10 seconds.
- The HOME prompt now quits with X instead of A, so a stray A press can't close the game.

### Fixed

- The Luma3DS Rosalina menu freezing the console when SELECT was pressed before L and Down.
- Long sounds are less likely to be cut off when many sounds play at once.

## November 2, 2026

### New

- HUD on the bottom screen, if you want it: the counters move to the touch screen and stay up while you play, so the top screen is all game. Turn it on with the HUD setting on the Game page.
- Spanish and German translations, picked with the Language setting on the Mods page.
- Sound works out of the box, the game's reverb included: no more dumping your DSP firmware.
- Remap any button, add up to two buttons on the touch screen, and set each screen's brightness.
- Audio setting: High priority keeps the music on time, Low priority trades a little of that for speed on an Old 3DS (see below), and Off turns the sound off.
- Quitting from the HOME button waits for the game to finish saving.
- The Luma3DS Rosalina menu now works while playing.
- The mods' buttons are always on the touch screen. To use the 3DS's own buttons for a mod instead, map its N64 buttons on the Controls page.
- The frame-rate readout on the bottom screen is off by default; Performance monitor on the Game page turns it on.

### Fixed

- The underwater tint and screen fades not reaching the sides of the wide screen.
- A ROM that fails the check at start is no longer deleted: the game says what's wrong and leaves the file alone.

### Old 3DS / 2DS

- Faster: 20-30 fps, up from 15-25.
- Faster loading with the CIA: it now holds the whole ROM in memory instead of reading it from the SD card.
- Smoother play: wireless and background services pause while the game runs; slight CPU allocation increase.
- Audio starts at Low priority, which gives about 5% more frames, but the music can run a little slow or crackle in busy scenes. Set Audio to High priority on the Game page to keep the music on time.
