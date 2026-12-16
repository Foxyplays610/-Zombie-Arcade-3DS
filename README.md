# Zombie Arcade 3DS

An original top-down arcade zombie shooter for Nintendo 3DS homebrew, featuring an obstacle-filled arena, survivor and zombie sprites, escalating zombie health and close-range melee combat.

## Downloads

Each successful GitHub Actions build produces two formats:

- `zombiearcade.3dsx` — launch from the Homebrew Launcher.
- `zombiearcade.cia` — installable HOME Menu title with a custom icon and banner.

The CIA is unsigned homebrew. Installing it requires a 3DS with custom firmware (such as Luma3DS) and an installer such as FBI. It will not install on a stock, unmodified 3DS. Use the CIA at your own risk and only on a console you are authorized to modify.

## Build

The GitHub Actions workflow uses the devkitPro devkitARM container, builds both formats, and publishes them as workflow artifacts and release downloads. CIA packaging uses bannertool and makerom.

## Controls

- Circle Pad: move
- A/B/X/Y: shoot right/down/up/left
- New Nintendo 3DS C-Stick: twin-stick aiming
- L/R/ZL/ZR: melee swing while a melee weapon powerup is active
- SELECT: start/restart
- START: quit
