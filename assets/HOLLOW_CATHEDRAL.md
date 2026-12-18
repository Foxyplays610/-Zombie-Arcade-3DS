# The Hollow Cathedral
Map 4, 56 x 36. A central nave, twin altar, four side cloisters and courtyard provide multiple routes. Collision, pathing and spawn clearance use the same tile geometry. Five recoverable lore notes use stable IDs 5–9; cult defeat records are persisted separately from existing saves.

| Rank | Robe | First wave | Behavior |
| --- | --- | --- | --- |
| Initiate | Plain purple | 1 | Walker |
| Disciple | Silver trim | 2 | Fast pursuit |
| Zealot | Crimson sash | 3 | Ranged orb |
| Warden | Gold shoulder trim | 4 | Armor |
| High Priest | Gold crown | 5, every fifth wave | Armor, rally, triple orbs |

The new atlas uses one 256×256 texture with four precomputed lighting grades. Existing Yard music is reused. No new real-world assets or permissions are required.

Host topology/rank test: `gcc -std=c11 tools/test_cathedral.c -lm -o /tmp/test_cathedral && /tmp/test_cathedral`
