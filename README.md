# Zombie Arcade

An original top-down zombie survival arcade game for Nintendo 3DS homebrew. Outskirts is a complete, explorable 72×36-tile town with housing, a police station, a market, a gas station, and a barricadable safehouse, and a two-floor general hospital.

## Downloads

Each successful Actions build publishes `zombiearcade.3dsx` (Homebrew Launcher) and `zombiearcade.cia` (installable HOME Menu title). CIA installation requires a compatible, already-modded console and installer; it does not install on stock hardware.

### Windows PC edition (64-bit)
Download [zombiearcade-windows.zip](https://github.com/Foxyplays610/-Zombie-Arcade-3DS/releases/download/latest/zombiearcade-windows.zip), extract it completely, then launch ZombieArcade.exe. The same original gameplay runs natively with WASD, mouse aiming and firing, keyboard shortcuts, and a clickable side panel. It is single-player, with standalone PC saves and fullscreen support. See `pc/PC_README.txt` for all controls.

The desktop build uses SDL2 and the shared game source, preserving the original 3DS asset pipelines. Build from a clean checkout with SDL2 development libraries, GCC, make, Python 3 and Pillow: `make -f pc/Makefile` (Windows: add `EXE=pc/dist/ZombieArcade.exe`). Run `make -f pc/Makefile smoke` to test all maps, lighting, and menus with SDL's dummy video/audio drivers.

## Startup

An eight-second original pixel-art introduction credits Foxyplays610 (creator and game design) and ChatGPT (programming assistance), then reveals Zombie Arcade. Press A, Start, or tap the lower screen to skip it (PC: Enter, Escape, or click the field terminal). It plays once on application launch and respects the audio setting.

## Controls (during a 3DS run)

- Circle Pad: move; ABXY: shoot right/down/up/left; New 3DS C-Stick: aim/fire.
- L/R/ZL/ZR: melee (knife available from the start).
- D-pad Up: search a nearby container, read a nearby note, or use hospital stairs; at the safehouse door, barricade it from inside or remove barricade.
- D-pad Down: reload (also automatic when firing at an empty magazine).
- D-pad Left: switch owned firearm; D-pad Right: flashlight.
- Touchscreen: status, inventory, map, zombie index; tap a gun to equip, medkit/bandage to heal, ammo meter to reload, search button to interact.
- START: pause or resume. SELECT/A: restart after game over. START on title exits.

## Outskirts survival

Crates can yield run-only upgrades, guns, ammunition or healing supplies. The backpack holds six healing items and each weapon has its own bounded reserve. The police armory opens at wave three. Barricade the safehouse from inside, stand still for four seconds with the room clear, and rest/resupply once per wave. The barricade can be broken by infected. Weather rotates through clear, rain, storm and fog; storms can temporarily cut street lighting. Lighting modes are selectable in the title/pause menus. Level Select still offers the four main chapters. At the start of wave 10, an east exit opens in Outskirts, Abandoned Yard and Ground Zero. The yellow route arrow and minimap guide you to the gate. Outskirts leads to the Highway, which opens its own east exit at wave 5 and leads to Abandoned Yard. Yard and Ground Zero currently connect directly to the next chapters; Hollow Cathedral remains endless until another chapter is added. Leaving is optional. Health, guns, ammo, inventory, run-only upgrades and score carry over while waves and map-local enemies reset. The Highway is not a selectable chapter.

The eastern general hospital has a ground-floor treatment wing and upstairs patient rooms. Use D-pad Up (PC: E) on its staircase. Five Outskirts notes recount the first outbreak; collected records appear in Context.

Travel shows a short loading screen with rotating field tips, an animated runner zombie and a progress bar. Walk through the open eastern boundary to travel.

## Build

GitHub Actions uses the devkitPro devkitARM container and creates both formats; asset conversion uses official tex3ds, and CIA packaging uses bannertool and makerom. Existing high scores remain in the same save file.

