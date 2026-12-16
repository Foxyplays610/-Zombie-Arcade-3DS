# Audio asset sources

All external sound effects are released under **CC0 1.0 Universal** by their respective libraries. The build fetches the pinned files and converts them to mono 22,050 Hz, 16-bit PCM for Nintendo 3DS playback. The HOME Menu banner uses a separate stereo 22,050 Hz PCM conversion.

| In-game role | Source asset | Source URL | License |
|---|---|---|---|
| Zombie groan / proximity | Awakening Zombie Groan 07 | https://sfxmint.com/sounds/zombie-groan-07 | CC0 1.0 |
| Zombie death / melee impact | Zombie Creature Death 18 | https://sfxmint.com/sounds/creature-death-18 | CC0 1.0 |
| Gunshot | Distant Rifle Gunshot 08 | https://sfxmint.com/sounds/impact-gunshot-08 | CC0 1.0 |
| Menu hover | Hover tick | https://pixelartvfx.com/free-assets/sounds/ui/ | CC0 1.0 |
| Menu confirmation | UI confirm | https://pixelartvfx.com/free-assets/sounds/ui/ | CC0 1.0 |

The downloaded source files are retained under the CI build directory; only the converted PCM samples are embedded in the game binary. The asset download and conversion step is performed by `tools/fetch_audio_assets.py`. No attribution is required by CC0, but the source list is retained here for transparency.
