# RetroAchievements for 3DS Virtual Console

Luma3DS / CTRPluginFramework plugin for exploring Virtual Console titles (NES, GB/GBC, etc.) and building toward RetroAchievements support.

**Current status:** Research + demo build. It can scan memory, set an emulated RAM base, watch an address, and fire a demo unlock notification. Full RetroAchievements (rcheevos evaluation + real server unlocks) is **not** implemented yet.

## What this build does

- Detects and displays the running Title ID
- Memory dump tool
- Set a RAM base address (for relative addressing)
- Pattern scanner (searches a process range for a hex byte pattern)
- Arm a demo watch: when a chosen address contains a chosen value, shows an on-screen "Achievement unlocked" notification
- Loads username/password from `sd:/_nds/ra_vc.cfg`
- Status screen

## Installation

1. Build the `.3gx` (see Building below).
2. Place it as:
   - `sd:/luma/plugins/<TITLEID>/plugin.3gx` for one title, or
   - `sd:/luma/plugins/default.3gx` for all titles
3. Launch a Virtual Console game and open the plugin menu (usually Select).

## Building

Requires the standard 3DS homebrew toolchain:

1. Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) (devkitARM + libctru).
2. Install CTRPluginFramework / libctrpf (from the [Blank Template](https://github.com/PabloMK7/CTRPluginFramework-BlankTemplate) or pacman).
3. Start from the Blank Template, replace `Sources/main.cpp` with the one in this repo, then run `make`.
4. Copy the resulting `.3gx` to the SD card.

## Configuration

Create `sd:/_nds/ra_vc.cfg`:

```
username=YourRAUsername
password=YourRAPassword
```

Credentials are stored in plain text (same limitation as the DS-on-3DS project until a better method is available).

## Using the research tools

1. Launch a VC title and open the plugin.
2. Use **Dump Memory** and **Scan for Pattern** to locate the emulated system's RAM inside the process.
3. Once you find a stable base, use **Set RAM Base**.
4. Use **Arm Demo Watch** to monitor an address (absolute or relative to the base). When the value matches, you get a demo unlock notification.

This is the practical way to reverse the memory layout of NES/GB/GBC Virtual Console processes, since public documentation of the exact RAM bases does not exist.

## What is still needed for real RetroAchievements

1. **Stable memory maps** per system (NES, GB, GBC) — discovered with the tools above.
2. **Game identification** — Title ID map or ROM hash from RomFS to a RetroAchievements Game ID.
3. **rcheevos integration** — Vendor the [rcheevos](https://github.com/RetroAchievements/rcheevos) library and provide a memory reader callback that uses `Process::Read` from the discovered base.
4. **Networking** — HTTP login, set fetch, and unlock submission via libctru (softcore first).
5. **Overlay** — Real unlock notifications (OSD is already usable).

GBA Virtual Console (AGB_FIRM) runs in a special mode and is out of scope for this plugin approach.

## Related work

- [Retroachievements-DS-on-3DS](https://github.com/BulbaTrainerYT/Retroachievements-DS-on-3DS) — Working hardware RA client for native DS games. Excellent reference for rcheevos, networking, and overlay patterns.
- CTRPluginFramework + Luma3DS plugin loader.

## License

Provided as-is for research and development. Intended for use with games you own.

Not affiliated with RetroAchievements or Nintendo.
