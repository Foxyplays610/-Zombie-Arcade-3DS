# Audio asset sources and licenses

The gameplay sound effects below are bundled as WAV files and converted during the build to mono 16-bit PCM at 22,050 Hz for Nintendo 3DS playback.

| File | Original source | Creator / pack | License |
|---|---|---|---|
| zombie_1.wav, zombie_16.wav, zombie_21.wav | https://opengameart.org/content/zombies-sound-pack | artisticdude, Zombies Sound Pack | CC0 1.0 |
| gunshot.wav, shotgun.wav, melee.wav, reload.wav | https://opengameart.org/content/512-sound-effects-8-bit-style | SubspaceAudio / Juhani Junkala, Essential Retro Video Game Sound Effects Collection | CC0 1.0 |

The WAV copies were sourced from the CC0-only mirror index at https://github.com/Mcamento8/open-game-sfx-index. The upstream pack pages and their included license files are authoritative. CC0 means no attribution is required; the credits above are retained for provenance.

The short menu hover and confirmation tones remain original, locally generated sounds. The original musical scores are composed specifically for Zombie Arcade and rendered offline by `tools/compose_music.py`; no external music or samples are used. They are: **Last Broadcast** (main menu), **Porch Lights** (Outskirts), **A Moment of Shelter** (pause), **Last Shift** (Abandoned Yard), and **First Light** (the eight-second one-shot startup ident). The soundtrack is stored as mono PCM16 at 16 kHz with circular echo and headroom, and transitions use separate persistent NDSP channels. Existing CC0 sound effects and banner audio are unchanged.

