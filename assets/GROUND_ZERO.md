# Ground Zero — story campaign map
Third selectable arena, replacing the old unfinished Dead Zone. Original 56×36 tile reactor grounds, multiple access doors, research/control rooms, decontamination and service facilities, optional contaminated puddles, and a locked archive opening at wave three. Same collision map is used for player, bullets, zombies, minimap and beam. Fictional contamination gameplay: stay on green hazard tiles to fill exposure; leave to recover. No real-world reactor or pathogen mechanics are simulated.

Five terminals reveal the fictional lore supplied by James: Drake Berry is the god of the universe, Tung Tung is the angel who gathers worthy souls, the disaster and the hospital patient, the blood-hungry parasite and its bite/scratch transmission, and the divine motive. Terminals pause the active run, are readable with UP/SEARCH from reachable nearby floor, and are tracked within the run. The archive contains an original symbolic winged apparition.

Leeches are fast mutants; Husks are slow armored mutants that appear from wave 2. Both have original pixel sprites and index entries. The map currently uses the existing industrial soundtrack.

Death: black screen with original blood-red dripping pixel lettering, “May you rest with Tung Tung”. Shows for 5 seconds, or can be advanced with A after 1.25 seconds, before the existing high-score entry or leaderboard. Saves and scoring formats are unchanged.

## Containment fusion

All four existing radiation pools have distinct region IDs. Two eligible ordinary infected in the same pool for 0.60 seconds combine into the Conflux; two Tanks instead become the Reactor Titan, a named boss with boosted HP, armor, a telegraphed radius pulse and a directional charge that stops at walls. Any prior damage is carried over; fusion changes two live enemies into one, with no fake kills or spawn-count changes. Existing boss and fused types cannot fuse further. Nearby idle infected are attracted to visible pools. Wave three reserves two ordinary spawn slots for Tanks on safe road near one outdoor pool when valid spawn positions exist; they can be intercepted before merging. The original pixel-art atlas, two index entries, pool warning and segmented boss bar keep the display legible and lightweight. Time Stop and Freeze halt fusion. Gameplay and world collision still use the original tile grid.
