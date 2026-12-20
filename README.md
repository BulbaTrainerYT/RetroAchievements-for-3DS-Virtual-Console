# RetroAchievements for 3DS Virtual Console

Prototype Luma3DS / CTRPluginFramework plugin that injects into Virtual Console titles (NES, GB/GBC, etc.) to explore memory and prepare for RetroAchievements support.

**Status:** Functional prototype. Loads, shows Title ID, can dump memory ranges, and checks for a config file. Full RA (rcheevos evaluation + server unlocks) is not yet implemented.

## Features (current)

- Detects and displays the running Title ID on load and via menu
- Memory dump tool (enter a hex address and view 32 bytes)
- Config file check (`sd:/_nds/ra_vc.cfg`)
- Status entry explaining the prototype stage
- Built on CTRPluginFramework (compatible with Luma3DS plugin loader)

## Installation (once built)

1. Build the `.3gx` (see below).
2. Place the resulting plugin as:
   - `sd:/luma/plugins/<TITLEID>/plugin.3gx` for a specific VC title, or
   - `sd:/luma/plugins/default.3gx` to load for all titles
3. Launch a Virtual Console game. The plugin menu opens with Select (or the Luma default).

## Building

Requires a standard 3DS homebrew toolchain:

1. Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) (devkitARM + libctru).
2. Install CTRPluginFramework / libctrpf (usually via pacman or from the [Blank Template](https://github.com/PabloMK7/CTRPluginFramework-BlankTemplate)).
3. Recommended: start from the [CTRPluginFramework-BlankTemplate](https://github.com/PabloMK7/CTRPluginFramework-BlankTemplate), replace `Sources/main.cpp` with the one in this repo, update `CTRPluginFramework.plgInfo` if desired, then `make`.
4. The output `.3gx` can be copied to the SD card as described above.

This repo currently provides the core `main.cpp` plus supporting files. You will need the standard linker script (`3gx.ld` or `3ds.ld`), Makefile from the blank template, and the CTRPF library to produce a binary.

## Configuration

Create `sd:/_nds/ra_vc.cfg` (plain text):

```
username=YourRAUsername
password=YourRAPassword
```

The prototype only checks that the file exists and can display its contents. Credentials are stored in plain text (same limitation as the DS-on-3DS fork until TLS or a better method is available).

## Next steps toward full RetroAchievements

1. **Game identification** — Map Title ID (or hash the embedded ROM from RomFS) to a RetroAchievements Game ID.
2. **Memory reader** — Locate the emulated system's RAM inside the VC process (pattern scan or fixed offsets per system). The Dump tool is the starting point for this research.
3. **rcheevos integration** — Vendor or link the [rcheevos](https://github.com/RetroAchievements/rcheevos) library (as done in the DS-on-3DS project) and evaluate the set every frame.
4. **Networking** — HTTP login, set fetch, and unlock submission using libctru (softcore first).
5. **Overlay** — Use OSD or a custom overlay for unlock notifications.
6. **Hardcore** — Will require server-side client recognition (same issue currently seen on the DS hardware client).

GBA Virtual Console (AGB_FIRM) is out of scope for this prototype because it runs in a special mode. Focus is on the emulated VC titles that load as normal 3DS processes.

## Related work

- [Retroachievements-DS-on-3DS](https://github.com/BulbaTrainerYT/Retroachievements-DS-on-3DS) — Working hardware RA client for native DS games on 3DS (excellent reference for rcheevos, networking, and overlay patterns).
- CTRPluginFramework and Luma3DS plugin system.

## License

Prototype code is provided as-is for research and development. Intended for use with games you own.

Not affiliated with RetroAchievements or Nintendo.
