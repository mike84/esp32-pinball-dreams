# Source credits and usage terms

This project integrates existing game code with an ESP32-S3 board adapter. Build tools retrieve the pinned upstream sources locally. Preserve their notices and check the terms of each component before distributing a combined build. No rights to third-party artwork, sound, game data or trademarks are granted here.

- [ESP32 arcade platform](https://github.com/mike84/esp32-arcade-platform/tree/2a8aa0717eb95d573542c16a35d4150366a2a5af) provides the wiring profiles, driver generation and partition layout. Its [source lock](https://github.com/mike84/esp32-arcade-platform/blob/2a8aa0717eb95d573542c16a35d4150366a2a5af/sources.json) identifies recrof’s Quake-ESP32S3 display sources and Duke3D-ESP32S3 codec setup. Neither game’s data is needed.
- Daniel Hepper’s public-domain 8×8 glyphs via Retro-Go.
- Table objectives were checked against the [Pinball Dreams guide](https://retrogames.biz/games/amiga/pinball-dreams/). Switches, scoring and physics use cabinet-specific rules.
