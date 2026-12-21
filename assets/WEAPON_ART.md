# Weapon sprite sheet
The weapon art in `assets/weapons.png` is original to Zombie Arcade. It is a **128 × 128 transparent PNG**, with 16 cells of 32 × 32 pixels, in row-major order. Replace this file with any correctly arranged PNG to supply your own artwork. Build generates the 3DS texture and four lighting variants; no game-code edit is required for art replacement if you preserve the anchors.

| Row | Column 1 | Column 2 | Column 3 | Column 4 |
|---|---|---|---|---|
| 1 | Pistol | Shotgun | SMG | Suppressed pistol |
| 2 | Suppressed shotgun | Suppressed SMG | Knife | Sword |
| 3 | Mace | Shield | Muzzle flash | Suppressed puff |
| 4 | Sword + shield icon | Legacy shotgun flash | Shotgun firing body | Shotgun custom flash |

Aim right, with the barrel/blade at y=16. The grip anchor for guns and blades is x=10, y=16. The rightmost muzzle positions are x=26, 30 and 28 for unsuppressed pistol, shotgun, SMG; x=31, 32 and 32 for suppressed variants. Shield, effects and the combined inventory icon are centered at (16,16). Coordinates are relative to a cell and muzzle positions refer to the outer edge. Leave the remaining space transparent. The original source art is not modified during the build.

**v77.0:** Foxyplays610’s two unaltered source drawings are retained in `assets/user_sprites/shotgun_normal.png` and `shotgun_fire.png`. The shared atlas uses cells 1, 14, and 15 for the normal pose, firing body, and flash respectively. The firing body is selected only during the existing unsuppressed visible firing effect; the flash retains its original colors at all grades. The suppressed variant remains unchanged. Use `python3 tools/refresh_shotgun.py` (Pillow required) to regenerate those three cells for editing; standard builds only pack the committed atlas.
