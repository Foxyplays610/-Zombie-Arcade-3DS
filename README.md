# Zombie Arcade 3DS

An original top-down arcade zombie shooter for Nintendo 3DS homebrew, featuring a compact obstacle-filled arena, survivor/zombie sprites, escalating zombie health and close-range melee combat.

## Build

This repository includes a GitHub Actions workflow using the devkitPro devkitARM container. Push to `main` or run the workflow manually from **Actions**. The build artifact is `zombiearcade.3dsx`.

## Controls

- Circle Pad: move
- A/B/X/Y: shoot right/down/up/left
- New Nintendo 3DS C-Stick: twin-stick aiming
- L/R/ZL/ZR: melee swing while a melee weapon powerup is active
- SELECT: start/restart
- START: quit

Requires a Nintendo 3DS with Homebrew Launcher to run the `.3dsx` build.
