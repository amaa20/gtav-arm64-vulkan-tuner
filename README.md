# gtav-arm64-vulkan-tuner

Companion tools for running the PC version of Grand Theft Auto V (~63 GB install) on
Android ARM64 devices (e.g. Exynos) through a Windows-compatibility layer with a
DirectX-to-Vulkan translation stack (DXVK/VKD3D-style wrappers).

The repository contains:

| File | Purpose |
|------|---------|
| `main.cpp` | RPF7 archive validator: checks that all main archives exist and have an intact header. |
| `commandline.txt` | Launch parameters tuned for a Vulkan translation layer on mobile hardware. |

> You must own a legitimate copy of the game. This repo ships no game files.

## Why a validator?

A 63 GB copy over USB/SD/cloud often ends with truncated or missing archives. Those
failures show up in-game as crashes, missing models, or black/corrupt textures, which
are easy to confuse with wrapper bugs. Check the files first.

`main.cpp` verifies, for each of `x64a.rpf` ... `x64w.rpf` (23 files):

- the file exists and is not empty or shorter than the 16-byte header;
- the magic is `RPF7` (bytes `52 50 46 37`, i.e. `0x52504637` read big-endian);
- the entry count and names block fit inside the file size;
- reports the encryption type (`OPEN`, `AES`, `NG`).

This is a header/structure check, not a full hash verification. A file corrupted in the
middle can still pass. Use Steam/Rockstar/Epic "verify files" on a PC for a full check.

## Build

Requires a C++17 compiler.

```sh
# Linux / macOS / Termux (pkg install clang)
g++ -std=c++17 -O2 -o rpfcheck main.cpp
# or
clang++ -std=c++17 -O2 -o rpfcheck main.cpp
```

Windows (MinGW or MSVC):

```sh
g++ -std=c++17 -O2 -o rpfcheck.exe main.cpp
cl /std:c++17 /O2 /EHsc main.cpp
```

## Usage

```sh
./rpfcheck /path/to/GTAV          # scan all x64a..x64w archives
./rpfcheck --file x64a.rpf        # check a single archive
```

Exit codes: `0` all valid, `1` one or more archives failed, `2` invalid directory.

Example output:

```
[ OK ] x64a.rpf     1523.4 MiB  entries=2417   enc=none (OPEN)
[FAIL] x64k.rpf     MISSING
Summary: 22/23 archives valid, 1 problem(s).
```

## Installing `commandline.txt`

1. Locate the game's root directory (the folder containing `GTA5.exe` and the `x64*.rpf` files),
   inside your wrapper's Windows prefix/container.
2. Copy `commandline.txt` into that folder.
3. Launch the game. Keep the file as a single line of flags; the game does not support comments.

### Flags used

| Flag | Reason |
|------|--------|
| `-DX11` | Use the DX11 path, the best-supported route in DXVK-style layers. |
| `-windowed -width 1280 -height 720` | Lower render resolution reduces VRAM and GPU load; windowed mode avoids many mode-switch issues in wrappers. |
| `-ignoreDifferentVideoCard` | Skips the GPU-change check that often resets settings on emulated adapters. |
| `-notablet` | Disables tablet/touch input handling that can interfere with emulated input. |
| `-vsync 0 -frameLimit 30` | A fixed 30 FPS cap gives steadier frame pacing than uncapped mobile GPUs. |

## Notes on black textures

No launch flag fixes black textures by itself. They are usually caused by VRAM
exhaustion or shader/driver issues in the wrapper. In practice:

- lower Texture Quality and avoid Very High / Ultra settings in-game;
- keep the shader cache enabled and let it build on first launch;
- use a recent GPU driver (Turnip, if your SoC supports it) or wrapper build;
- validate your archives with `rpfcheck` before troubleshooting further.

Flag behavior varies between wrapper versions. Treat `commandline.txt` as a starting
point and tune it for your device.

## License

MIT
