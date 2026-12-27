# Zombie Arcade

An original top-down zombie survival arcade game for Nintendo 3DS homebrew and Windows PC.

## Download the latest version

**[Latest official release — version and downloads](https://github.com/Foxyplays610/-Zombie-Arcade-3DS/releases/latest)**

<!-- BEGIN LATEST DOWNLOADS -->
**Current release: v81.0 — Christmas Of The Dead**

| Platform | Direct download | How to play |
| --- | --- | --- |
| **Nintendo 3DS — HOME Menu** | **[Download CIA — v81.0](https://github.com/Foxyplays610/-Zombie-Arcade-3DS/releases/download/latest/zombiearcade-v81.0.cia)** | Install on a compatible, already-modded 3DS. |
| **Nintendo 3DS — Homebrew Launcher** | **[Download 3DSX — v81.0](https://github.com/Foxyplays610/-Zombie-Arcade-3DS/releases/download/latest/zombiearcade-v81.0.3dsx)** | Use the Homebrew Launcher. |
| **Windows PC (64-bit)** | **[Download Windows ZIP — v81.0](https://github.com/Foxyplays610/-Zombie-Arcade-3DS/releases/download/latest/zombiearcade-v81.0-windows.zip)** | Extract the entire ZIP, then open ZombieArcade.exe. |
<!-- END LATEST DOWNLOADS -->

The latest release page is the permanent bookmark. Each playable download shows its version in the link and filename; older versioned files are removed when a new tested release is published. Both editions are built from the same commit and published together. If a new build fails, the last working release remains available.

Only the **latest** release is distributed for play. GitHub's automatic source archives and the repository history are for development, not playable downloads. The in-game Legacy archive remains intact.

### About the game

Outskirts is a complete, explorable 72×36-tile town with housing, a police station, a market, a gas station, a barricadable safehouse and a two-floor general hospital.

The same original gameplay runs natively on Windows with WASD, mouse aiming and firing, keyboard shortcuts, and a clickable side panel. It is single-player, with standalone PC saves and fullscreen support. See [PC controls](pc/PC_README.txt).

## Startup

An eight-second original pixel-art introduction credits Foxyplays610 (creator and game design) and ChatGPT (programming assistance), then reveals Zombie Arcade. Press A, Start, or tap the lower screen to skip it (PC: Enter, Escape, or click the field terminal). It plays once on application launch and respects the audio setting.

## Controls (during a 3DS run)

- Circle Pad: move; ABXY: shoot right/down/up/left; New 3DS C-Stick: aim/fire.
- L/R/ZL/ZR: melee (knife available from the start).
- D-pad Up: collect nearby drops, search containers, read notes, or use stairs; at the safehouse door, put up or remove its planks. Walk near a drop to auto-collect it.
- D-pad Down: reload (also automatic when firing at an empty magazine).
- D-pad Left: switch owned firearm; D-pad Right: flashlight.
- Touchscreen: status, inventory, map, zombie index; tap a gun to equip, medkit/bandage to heal, ammo meter to reload, search button to interact.
- START: pause or resume. SELECT/A: restart after game over. START on title exits.

## Outskirts survival

Crates can yield run-only upgrades, guns, ammunition or healing supplies. The backpack holds seven healing items (eight with the backpack skill) and each weapon has its own bounded reserve. The police armory opens at wave three. Barricade the safehouse from inside, stand still for four seconds with the room clear, and rest/resupply once per wave. The barricade can be broken by infected. Weather rotates through clear, rain, storm and fog; storms can temporarily cut street lighting. Lighting modes are selectable in Settings, accessible from the title and pause menus. Level Select still offers the four main chapters. At the start of wave 7, an east exit opens in Outskirts and Ground Zero, and a north exit opens in Abandoned Yard. The yellow route arrow and minimap guide you to the gate. Outskirts leads to the Highway, whose east exit opens at the start of wave 3 and leads to Abandoned Yard. Abandoned Yard leads north onto the Dirt Road, a winding dirt track with avoidable green contamination pools, and its north exit opens at the start of wave 3 to enter Ground Zero from the south. Ground Zero leads east into the Forest, a winding wooded trail with supply clearings and a wave-three eastern exit to Hollow Cathedral, whose hidden staircase leads to the Dungeon at wave seven. Leaving is optional. Health, guns, ammo, inventory, run-only upgrades and score carry over while waves and map-local enemies reset. The Highway, Dirt Road and Forest are not selectable chapters. Contamination works like Ground Zero: exposure builds on green puddles and drains on dry ground.

The eastern general hospital has a ground-floor treatment wing and upstairs patient rooms. Use D-pad Up (PC: E) on its staircase. Five Outskirts notes recount the first outbreak; collected records appear in Context. Recovered Notes presents a numbered story timeline, earliest events first across all maps, with gaps reserved for unrecovered records. Use Up/Down to read in order, Left/Right or L/R to change pages, or tap the page arrows. Existing unlocks are preserved.

### Traveler's Map

Open **Context > Traveler's Map** from the main menu, or open the local **Map** tab during a run and tap **World Map >** (PC shortcut: **T**). The world map pauses the run; B/Start or Escape returns to it. The original local minimap is still available. Illustrated landmarks show the four main chapters; the Highway, Dirt Road and Forest are the three named transit routes. Gold route legs represent actual completed transitions, and the pin marks the active location (or last recorded location from the menu). Direct Level Select marks the visited location, not the connected roads. Travel history is stored separately in `zombiearcade.travel` and persists across runs and restarts. Versions before v72 have no travel file, so history starts empty rather than inventing past journeys. Earlier v72 direct journeys from Ground Zero to Hollow Cathedral are retained as historical records; they do not mark the new forest or its roads traveled.

Travel shows a short loading screen with rotating field tips, an animated runner zombie and a progress bar. Walk through the indicated open boundary to travel.

## Build

GitHub Actions builds both platforms from the same commit and runs the existing regression and Windows smoke tests before publishing one release. The 3DS job uses devkitPro devkitARM, tex3ds, bannertool and makerom. The desktop build uses SDL2 and the shared game source. Build locally with SDL2 development libraries, GCC, make, Python 3 and Pillow: `make -f pc/Makefile` (Windows: add `EXE=pc/dist/ZombieArcade.exe`). Use `make -f pc/Makefile smoke` for a local smoke test. Existing high scores remain in the same save file.

### v73.0 stability update

Bestiary counters unlock immediately in memory; ordinary, cult and fusion records are saved during a quiet wave intermission or when leaving gameplay, rather than during a defeat. Sound effects use shared immutable audio samples. Stereoscopic output keeps depth and the flashlight while reducing secondary decorative passes; contiguous Cathedral shadows are batched. Navigation and collision checks avoid redundant work, failed spawn attempts back off, piercing projectiles no longer repeatedly hit clustered targets, and boss drops avoid blocked tiles. No maps or lore were added.

### v74.0 — The Dungeon

- The hidden staircase between the Hollow Cathedral statues opens at wave 7 and leads directly into the new main-level dungeon. No new transit level.
- Watch the throne-room cinematic, then choose whether to rescue Scott. Rescue him to prevent the second phase; decline and Josh transforms at 30% health.
- The traveler map tracks the direct dungeon route. Existing save data and chronological notes remain intact. After the encounter, regular survival waves begin.

### v74.1 — The Dungeon: Sprite Refresh

- Remastered character art, enemy variants, all 45 fusions, cultists, weapons and environmental textures with additional hand-authored shading and detailing.
- The Dungeon cast uses 64-pixel sprites, with new kneeling and transformed poses. Collectibles have 12 distinct icons.
- Fixed the subtitle layer so cinematic dialogue is visible. Existing collision, encounters, controls, save IDs and map routes are unchanged.

### v74.2 — The Dungeon: Cinematic Refresh

The Dungeon introduction now uses a gameplay-style overhead camera, remastered cast sprites, an original brass-framed typewriter dialogue panel, and timed sound effects. The rescue choice and boss outcomes are unchanged.

### v74.3 — The Dungeon: The Altar

Scott is now at the west-wall ritual altar in the cinematic and playable room; the old ritual cage is removed. Drake’s partner’s cage and both boss outcomes remain unchanged.

### v74.4 — The Dungeon: Altar Continuity

Scott and the west-wall altar now appear during the entire throne-room introduction, including Josh’s warning, and remain in place for the rescue choice.

### v74.5 — The Prophet’s Wrath

Josh uses three magical attacks in his first phase: Prophet’s Volley (ranged spread), Consecration Ring (close-range AoE) and Marked Sigil (locked-location AoE). When ascended, he adds Astral Crown (radial orb barrage) and Eclipse Ring (dodge inside or outside the ring), with faster follow-up casts. Rescue Scott to prevent the second phase. No new levels.

### v74.6 — Combat Effects

New persistent **Combat Effects** toggle (now in Settings, accessible from the main and pause menus) (off by default). Enables brief stylized red and gold hit particles and a non-graphic defeat pulse; turning it off immediately clears the optional effects. The fixed-size effects pool avoids per-kill allocations or save writes. Josh’s moveset and all routes are unchanged.

### v75.0 — The Prophet’s Last Words

- Josh drops a Cursed Cult Relic in a new half-health cinematic. Walk over the violet-marked pickup to add it to Items; story items do not consume medical bag slots. The item remains available until collected.
- If Scott was not rescued, Josh approaches the altar and invokes a forbidden ritual, presented through a non-graphic magical transition. The ascended fight remains intact.
- Both paths conclude with Josh's plea and the revelation of Drake's hiding place in a big city to the north, followed by a non-graphic cutaway. Ordinary survival waves resume only after the ending.
- Chapter 2 and the relic’s future spawn rate have not been added.

### v75.1 — The Curse Released
Both Josh endings feature a relic activation, a muffled magical boom during the blackout and red arcane energy with crystal fragments when the scene returns. Rescue and loot progression are unchanged.

### v75.2 — The Walker Redesign
The first enemy sprite drawn by Foxyplays610 has been adapted into the game's 32-pixel, three-frame Walker animation. Its pale shirt, green skin, teal trousers and reaching pose carry through all lighting grades. All other zombies and gameplay are unchanged.

### v75.3 — The Spitter Redesign
The creator's Spitter receives a rounded green silhouette, teal trousers, animated charge-up, spore-pop sound and falling green spores. Projectile timing, speed, collision and damage are unchanged.

### v76.0 — The Rustic Menu

The title and pause menus now use weathered wood, warm brass and a dusk skyline. Main menu: Start Game, Select Level, Context and Settings. The Settings tab groups Survival Mode (next run), Sound, Day/Night lighting, Graphics, 3D Mode (PC: Display) and Combat Effects. D-pad/arrow keys and A/Enter or touch/click select options; B/Start/Escape or the Back button returns to the originating menu. All existing lighting modes, level selection, settings file formats, and archive entries remain intact.

### v77.0 — The Shotgun Redesign

Foxyplays610’s original normal and firing shotgun drawings are adapted to the existing top-down weapon atlas. The firing body and orange flash use the existing visual firing timer and wall-visibility check. All directions, lighting grades and mirrors are supported. Damage, timing, collision, other weapons and the suppressed variant are unchanged.

### v78.0 — The Survivor Redesign

Foxyplays610’s original James artwork now supplies the four directions and three animation poses of the player sprite, adapted to the existing 32-pixel perspective. The same cells appear in gameplay, HUD character art and dungeon dialogue scenes. All four lighting grades are generated in the same 512×512 atlas. Movement, weapons, hitboxes, camera and the maps are unchanged.


### v79.0 — Combat & Quality of Life

- Weapon-specific ammo caches and color-coded drops: pistol, shotgun and SMG use separate reserves. The pistol fires once per new press; other firing controls are unchanged.
- Tanks have 50% more health than the previous multiplier, rounded up, with a proportional health bar.
- Drops are placed on accessible ground, last longer, and can be collected at closer range automatically or with E (PC) / D-pad Up (3DS). Context prompts use the actual platform controls. Use the interact button to remove safehouse planks; a durability bar shows the barricade's remaining strength.
- Wave tracker: main levels show progress toward 10, transit levels toward 5. The tracker indicates an unlocked exit and displays the actual wave beyond the threshold. The Dungeon has no onward exit; its boss and post-boss survival are indicated separately.
- Pause > Save & Quit creates a local checkpoint. Continue Run restarts the saved wave on the same map with inventory, ammo, equipment and upgrades. The live enemies, position, partial wave, score, remaining life, timed buffs and opened crates are not saved. Dungeon rescue and relic milestones are retained; an unfinished boss restarts from phase one. A new run requires confirmation if a checkpoint exists.
- Optional cartoon condiment pixels settle on the ground; defeat stains hold for 30 seconds then fade over four seconds. Fixed-size pools keep rendering bounded (oldest ordinary stains can be recycled in dense combat). Dungeon relic debris persists until leaving the stage and is restored after continuing a completed boss checkpoint. Settings > Combat Effects controls these effects, off by default.
- Legacy labels for 76.0–78.0 corrected without altering their historical previews. No new levels or routes.


### v80.0 — Rush & Progression

- Route exits now open at wave 7 in main chapters and wave 3 in travel stages. Waves 5–7 are Rush waves, with all active infected alerted and an original faster soundtrack. Players may stay and continue surviving.
- Player movement +10%, smaller collision body; normal infected movement +5%; Tank HP ×2.5 and armored HP ×4 compared with v79. Healing and ammo finds are rarer; reserve capacity increases 20% and the shared healing bag increases from six to seven slots (rounded).
- Two residential upstairs rooms in Outskirts, with linked stairs, spawns on both floors, minimap markers and infected navigation in either direction. No new travel stages.
- The title menu's Skill Tree contains 17 modest permanent Combat, Mobility and Survival skills. Finish waves and the Dungeon encounter to earn points. Unlock the Arcane Projector, Blast Charge and Flame Orb as rare in-game loot. Gear tab offers their fictional magic effects, materials for repairing barricades, and the unlockable dodge.
- Choose Easy, Normal or Hard for the next run independently of Survival Mode. Each completed wave offers a supply, field kit or adrenaline reward, plus a modest reserve refill. Crates visibly change when searched; environmental footsteps, creaks and wind are generated original effects.
- Save & Quit still restarts the saved wave; it now retains difficulty, special gear and run statistics. Permanent skills use a separate local checksummed file. v79 saves are accepted and migrate on the next save.
- PC shortcuts: G opens gear, 4/5/6 use the three magic items, B repairs, V dodges. On 3DS, use the bottom-screen gear tab or SELECT to dodge. Arrow keys / D-pad select skills and A / Enter unlocks them.


### v82.0 — Echoes of the Dead

- Context → Easter Eggs tracks permanent discoveries, with hidden slots until found. Explore existing maps for little tales, surprising objects, the original dot arcade cabinet, hidden garden and Ashen Reapers.
- Seven original Amber Echoes reveal the Saiygen skill branch. Ascended Survivor unlocks a temporary form charged by actual life loss (two nonfatal hits, no charge while transformed). Activate it on the Status tab, or press C on PC. The strongest mastered form is selected automatically. Complete 10 stage-I and 25 stage-II transformations to advance; duration 30/25/20 seconds, damage bonus 20/35/50%, movement 10/15/20%. Permanent progress is stored separately from run saves.
- Original equipment: rare Rift Ray (1/1000 crate bonus, 20-cell magazine), Ember Reaper (Ashen Reapers discovery, 90 seconds), and Relics of the Forgotten Hero cosmetic (2/1000 crate bonus, toggle in Easter Egg Index). Rift ammo is separate and scarce; existing healing remains unchanged.
- Save & Quit retains Rift Ray and Ember Reaper equipment at the start of the saved wave. Versions 1 and 2 checkpoints still load. No new levels; previous Legacy entries remain unchanged.

### v81.0 — Christmas of the Dead
- Settings → Holidays: Automatic (default), Disabled, or any of eight holiday themes. Changes apply immediately, including during a paused run, and are saved separately.
- Local calendar windows (recur every year): Christmas Dec 1–30, New Year Dec 31–Jan 2, Valentine's Feb 7–14, St. Patrick's Mar 10–17, Easter from one week before through Easter Monday (Gregorian Western Easter; St. Patrick's has priority in an overlap), Independence Day Jul 1–4, Halloween Oct 1–31, Thanksgiving from one week before through the fourth Thursday in November (US).
- Original pixel decorations, snow, confetti, seasonal leaves, costumes and festive scenery. Cosmetic only; no level, wave, item, difficulty, checkpoint, or underlying weather-rule changes. Bounded decoration and particle counts for both graphics modes.

### v80.1 — Healing Scarcity

Random medkits, bandages and Extra Life pickups are now 90% rarer **relative to v80.0**, across all difficulties and maps. Rejected healing crates are empty; other loot rates, starting inventory, safehouse rest, chosen wave rewards and save compatibility are unchanged.
