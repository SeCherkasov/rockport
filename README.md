# Rockport: a research port of Need for Speed: Most Wanted (2005)

[Русская версия](README.ru.md)

Rockport is a C++20 reimplementation of Need for Speed: Most Wanted (2005),
built by studying the original PC executable. It does not need `speed.exe` to
compile or run, and it does not bundle the retail game or a complete game-data
set.

> **Research project only.** This is an unofficial reverse-engineering and
> compatibility effort. It is not affiliated with, sponsored by, or endorsed
> by Electronic Arts. The retail game is not bundled. You must provide your own
> legally obtained copy of the game data.

## Development status: paused

Work on Rockport is paused. The author is tired of the recent wave of
static-recompilation projects and does not want to spend another six months
polishing a project that may never find an audience. The core game code is
largely complete; the x86-64 port is roughly **65% finished**. That figure is
an estimate based on feature and gameplay coverage, not a line count. It weighs
the completed x86-64 foundation, boot-to-menu path, free roam, and first career
race against the still-unverified career branches, pursuits, saves, weather and
graphics combinations, and full gameplay acceptance.

## Where the project stands

| Build | Status |
|---|---|
| i686 Linux and Windows | Reference build; the most complete game implementation |
| x86-64 (x64) Linux | Intro, front-end, and limited race/save checks work; **incomplete** |
| x86-64 Windows | Cross-builds as PE32+, but has not had a full gameplay pass |

**The x86-64 port is not finished.** It does not yet match i686 across every
race, career state, pursuit, save, and menu transition, and its stability and
performance are not guaranteed. Treat x64 as a work in progress that is useful
for research and side-by-side testing, not as a drop-in replacement for the
i686 build.

The project targets the **PC 1.3 release (2005)**. The supported analysis target
is `speed.exe` (6,029,312 bytes; SHA-256
`80774c2e5d619b4f120b48d4462896fd504c263399d203a238769cffde1d253c`). That
executable is only an analysis reference; a user-supplied game data tree is what
Rockport needs at runtime.

## What it can do

- Render through **Vulkan 1.3**, which is the default and requires a device
  with dynamic rendering support.
- Fall back to the **OpenGL 4.6 core** renderer.
- Keep the stock **Options → Video → Display** and **Advanced** pages. A
  temporary **Options → Extended** page adds the graphics profile, shadow
  resolution, gamma, brightness, motion blur, and the performance overlay.
- Adjust gamma and brightness independently from 50% to 150% in 5% steps.
  At 100% the selected graphics profile is left visually untouched.
- Expose VSync and an FPS limit under Advanced, with PC, Xbox 360, and Enhanced
  graphics profiles.
- Play VP6 movies and EA ADPCM R3 audio through dynamically linked
  **FFmpeg 8.0.1** libraries (LGPL 2.1 or later).
- Use gamepad profiles, platform-specific button icons, and stick dead zones.
- Build native Linux ELF32/ELF64 and Windows PE32/PE32+ binaries that share
  game logic and preserve the same binary layouts for data, saves, and packages.
- Keep configuration and logs beside the executable, and back up saves with
  `make save-backup`.

`assets/` and `icon/` contain project material. The generated Xbox 360 profile
packs are an exception: they may embed a compatibility `RVM_MASK` texture
imported from user-supplied game data. Those generated packs are not relicensed
under 0BSD. NFS: Most Wanted data must be supplied separately by the person
running the port.

## Build requirements

- CMake 3.20 or newer, Ninja, and GNU Make.
- GCC/G++ with C++20 support. MSVC is not supported.
- Python 3.10+ for the i686 builds and the analysis tooling.
- Git LFS for the bundled Xbox 360 texture pack; run `git lfs install` before
  cloning.
- Linux x64: SDL2 development headers, `glslangValidator`, a Vulkan loader,
  and either a Vulkan 1.3 or OpenGL 4.6 driver. XRandR headers are optional.
- Linux i686: 32-bit glibc, libstdc++, SDL2, and matching graphics drivers.
- Windows: MinGW-w64 GCC for x86-64 and/or i686.
- FFmpeg: a C compiler for the target platform and `make`. Configure fetches
  the pinned Vulkan headers; the first build downloads the FFmpeg 8.0.1 source
  archive.

For offline or pre-seeded FFmpeg builds, use `NFS_MOVIE_CODEC_PREFIX` and
`NFS_MOVIE_CODEC_SOURCE_ARCHIVE`. See `cmake/dist-build.md` for the packaging
details.

## Building

```sh
make linux-x64      # ELF64: dist/rockport-x64 and dist/lib/rockport-modules-x64.so
make windows-x64    # PE32+: dist/rockport-x64.exe and the x64 modules
make                # both x64 targets: linux-x64 and windows-x64
make linux          # reference i686 Linux build: dist/rockport
make windows        # reference i686 Windows build: dist/rockport.exe
make binaries       # x64 and i686 for both operating systems
make test           # host-side tests that do not need the game
```

The first x64 configure needs network access for Vulkan-Headers, and the first
build needs it for FFmpeg unless those dependencies are provided locally. The
build never copies `speed.exe` and never extracts assets from the retail
executable.

## Game data and running

Copy the directories from your own installed game into `dist/data/`. If the
game lives elsewhere, point `GAME_DIR` at it during the build:

```sh
GAME_DIR="/path/to/NFSMW" make linux-x64
```

Run the resulting build with:

```sh
./dist/rockport-x64          # Linux x86-64
./dist/rockport              # Linux i686
./dist/rockport-x64.exe      # Windows x86-64
./dist/rockport.exe          # Windows i686
```

| Item | Location |
|---|---|
| Game data | `dist/data/` |
| Profiles and saves | `dist/saves/` |
| Save backups | `dist/saves/backups/latest.tar.gz` |
| Configuration and log | `dist/rockport.cfg`, `dist/rockport.log` |

Take a save snapshot before gameplay testing:

```sh
make save-backup
```

`rockport.cfg` accepts `renderer vulkan` or `renderer opengl`, along with the
screen mode, resolution, VSync, FPS limit, and diagnostic options. Invalid
values are reported in `rockport.log` and ignored.

## Known limitations

- The x86-64 build is incomplete: not every subsystem, state transition, save,
  or graphics setting has been verified against i686.
- Performance and stability on x86-64 are not guaranteed across all races,
  pursuits, and menus.
- Windows x64 has mainly been checked through cross-compilation; full native
  gameplay validation is still pending.
- The network stack and LAN hosting are not implemented.
- The repository does not contain the retail game or a complete game data set.
  Generated compatibility packs are not a substitute for retail data.

## Repository layout

| Directory | Purpose |
|---|---|
| `src/app/`, `src/game/runtime/` | Native entry point and game lifecycle |
| `src/game/` | Game modules and reconstructed calculations |
| `src/core/` | Configuration, address labels, call thunks, and bindings |
| `src/platform/` | System services, Vulkan/OpenGL, and platform code |
| `assets/`, `icon/` | Project-authored assets, icons, and profiles |
| `cmake/` | Build targets, toolchains, and dependency packaging |
| `data/` | Analyzer annotations and known-exception baselines |
| `tools/`, `tests/` | Analysis tools and host-side tests |

## License

Project-authored code and assets, excluding generated profile packs, are
released under **0BSD**; see `LICENSE`. You may use, modify, and redistribute
them without a fee, subject to the standard warranty disclaimer.

The 0BSD grant covers only material the contributors are entitled to license.
It does not cover generated Xbox 360 packs that embed data derived from the
game, and it does not grant rights to NFS: Most Wanted, Electronic Arts assets,
or other third-party material. It also does not make distributing parts of the
original game lawful. Reconstructed fragments are provided strictly for
research and interoperability.

FFmpeg is used as a separate dynamic dependency under LGPL 2.1 or later. The
exact source archive and build conditions are documented in
`cmake/dist-build.md`.

