# Zombie Arcade 3DS

An original top-down zombie survival arcade game for Nintendo 3DS homebrew. Outskirts is a complete, explorable 56×36-tile town with housing, a police station, a market, a gas station, and a barricadable safehouse.

## Downloads

Each successful Actions build publishes `zombiearcade.3dsx` (Homebrew Launcher) and `zombiearcade.cia` (installable HOME Menu title). CIA installation requires a compatible, already-modded console and installer; it does not install on stock hardware.

## Controls (during a run)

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