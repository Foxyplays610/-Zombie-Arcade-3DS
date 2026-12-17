# Weapon sprite sheet
The weapon art in `assets/weapons.png` is original to Zombie Arcade. It is a **128 × 128 transparent PNG**, with 16 cells of 32 × 32 pixels, in row-major order. Replace this file with any correctly arranged PNG to supply your own artwork. Build generates the 3DS texture and four lighting variants; no game-code edit is required for art replacement if you preserve the anchors.

| Row | Column 1 | Column 2 | Column 3 | Column 4 |
|---|---|---|---|---|
| 1 | Pistol | Shotgun | SMG | Suppressed pistol |
| 2 | Suppressed shotgun | Suppressed SMG | Knife | Sword |
| 3 | Mace | Shield | Muzzle flash | Suppressed puff |
| 4 | Sword + shield icon | Shotgun flash | Reserved | Reserved |

Aim right, with the barrel/blade at y=16. The grip anchor for guns and blades is x=10, y=16. The rightmost muzzle positions are x=26, 30 and 28 for unsuppressed pistol, shotgun, SMG; x=31, 32 and 32 for suppressed variants. Shield, effects and the combined inventory icon are centered at (16,16). Coordinates are relative to a cell and muzzle positions refer to the outer edge. Leave the remaining space transparent. The original source art is not modified during the build.
