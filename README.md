# Zombie Arcade

An original top-down zombie survival arcade game for Nintendo 3DS homebrew. Outskirts is a complete, explorable 56×36-tile town with housing, a police station, a market, a gas station, and a barricadable safehouse.

## Downloads

Each successful Actions build publishes `zombiearcade.3dsx` (Homebrew Launcher) and `zombiearcade.cia` (installable HOME Menu title). CIA installation requires a compatible, already-modded console and installer; it does not install on stock hardware.

### Windows PC edition (64-bit)
Download [zombiearcade-windows.zip](https://github.com/Foxyplays610/-Zombie-Arcade-3DS/releases/download/latest/zombiearcade-windows.zip), extract it completely, then launch ZombieArcade.exe. The same original gameplay runs natively with WASD, mouse aiming and firing, keyboard shortcuts, and a clickable side panel. It is single-player, with standalone PC saves and fullscreen support. See `pc/PC_README.txt` for all controls.

The desktop build uses SDL2 and the shared game source, preserving the original 3DS asset pipelines. Build from a clean checkout with SDL2 development libraries, GCC, make, Python 3 and Pillow: `make -f pc/Makefile` (Windows: add `EXE=pc/dist/ZombieArcade.exe`). Run `make -f pc/Makefile smoke` to test all maps, lighting, and menus with SDL's dummy video/audio drivers.

## Controls (during a 3DS run)

- Circle Pad: move; ABXY: shoot right/down/up/left; New 3DS C-Stick: aim/fire.
- L/R/ZL/ZR: melee (knife available from the start).
- D-pad Up: search a nearby container; at the safehouse door, barricade it from inside or remove barricade.
- D-pad Down: reload (also automatic when firing at an empty magazine).
- D-pad Left: switch owned firearm; D-pad Right: flashlight.
- Touchscreen: status, inventory, map, zombie index; tap a gun to equip, medkit/bandage to heal, ammo meter to reload, search button to interact.
- START: pause or resume. SELECT/A: restart after game over. START on title exits.

## Outskirts survival

Crates can yield run-only upgrades, guns, ammunition or healing supplies. The backpack holds six healing items and each weapon has its own bounded reserve. The police armory opens at wave three. Barricade the safehouse from inside, stand still for four seconds with the room clear, and rest/resupply once per wave. The barricade can be broken by infected. Weather rotates through clear, rain, storm and fog; storms can temporarily cut street lighting. Lighting modes are selectable in the title/pause menus. The selected level stays active through successive waves, including bosses.

## Build

GitHub Actions uses the devkitPro devkitARM container and creates both formats; asset conversion uses official tex3ds, and CIA packaging uses bannertool and makerom. Existing high scores remain in the same save file.
