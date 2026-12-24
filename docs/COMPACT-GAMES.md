# Sound Rescue standalone size baseline

## M6 Sound Rescue size comparison

**ARM64 exceeds the 65,536-byte transfer target by 2,376 bytes.** ARMv6 has just 44 bytes left before any further RNET overhead. Both builds grew by about 5.2 KiB compressed. The earlier RC1 result below predates the RC6 game and its [M6 migration](RC4-RESCUE.md).

The [M6 size investigation](RC4-SIZE.md) isolates the growth, tests smaller packages and compares their drawing speed with the performance build.

Before uses Sound Rescue RC6 at `8c50c35` with Amber8 RC3. After uses the same game with the local M5 SDL3 package and M6 host. All sizes are bytes. Compare each architecture to itself.

| Compact game-only transfer | Before | After | Growth | Remaining |
|---|---:|---:|---:|---:|
| Pi 3 ARM64, filtered XZ | 62,588 | 67,912 | +5,324 | −2,376 |
| Zero W ARMv6, filtered XZ | 60,240 | 65,492 | +5,252 | 44 |
| Pi 3 ARM64, ordinary XZ | 64,372 | 69,876 | +5,504 | −4,340 |
| Zero W ARMv6, ordinary XZ | 62,416 | 67,876 | +5,460 | −2,340 |

Both compact builds use Apple Clang 21, `-Oz`, split sections, garbage collection, full LTO, `--lto-O2`, `--eh-frame-hdr` and stripping. The compact executables grew from 136,928 to 150,128 bytes on ARM64 and 138,204 to 150,704 on ARMv6. ARM64 used LLD 22. The bundled linker crashed during ARMv6 LTO, so both ARMv6 builds used LLD 23.1.8 from LLVM-MinGW. Use the USTAR and XZ procedure below with version `1.0.0-rc.6`, target `aarch64-linux-gnu` or `arm-linux-gnueabihf`, and filter `--arm64` or `--arm` respectively. Each archive contains the executable with compiled assets and Amber8 code, a manifest and one copy of the identical license. SDL3 is a system dependency. Decompression recovered every tar byte. Final RNET framing and authentication are excluded.

These are size experiments. The HDMI timings apply to the performance builds. The compact binaries still need runtime and performance checks. Local scripts and results are in `build/logs/m6/sizes/`.

### Standard release files

| Platform | Executable before | Executable after | Download before | Download after | Download growth |
|---|---:|---:|---:|---:|---:|
| Pi 3 ARM64 DEB | 220,976 | 243,088 | 118,770 | 129,572 | +10,802 |
| Zero W ARMv6 DEB | 250,084 | 268,640 | 131,406 | 140,814 | +9,408 |
| Universal macOS ZIP | 591,456 | 631,312 | 3,120,547 | 3,139,721 | +19,174 |
| Windows x64 ZIP | 1,119,744 | 1,136,128 | 2,463,720 | 2,471,858 | +8,138 |

These are measured archive lengths and the executable sizes inside each local release build. The Pi packaging scripts added an unwind index in M6. The matched-linker control in the M6 report includes that index on both sides, which explains the different baseline executable sizes. Desktop ZIPs bundle SDL3. Archive metadata can vary between builds.

## Historical RC1 comparison

The ARM64 cross-build fits the 65,536-byte target provisionally, with **5,160 bytes left**. Check the installed dependencies, actual RNET verification overhead and physical Pi behavior before deciding whether to build a shared runtime. No game content was removed.

## Whole-build measurements in bytes

Each row adds one change to the preceding row. XZ uses the stripped executable unless marked raw. Package savings compare with the optimized standalone LTO control. Negative savings indicate extra bytes.

| Build | Raw ELF | Raw XZ | Stripped ELF | Stripped XZ | Provisional package | Savings | Target margin |
|---|---:|---:|---:|---:|---:|---:|---:|
| Current -O2 | 244,352 | 94,424 | 215,128 | 89,240 | 90,144 | −28,036 | −24,608 |
| Replace -O2 with -Oz | 194,560 | 72,580 | 147,128 | 64,032 | 64,884 | −2,776 | 652 |
| Split sections and discard unused ones | 194,976 | 72,520 | 147,056 | 64,012 | 64,848 | −2,740 | 688 |
| Add full LTO | 171,792 | 67,980 | 130,200 | 61,216 | 62,108 | 0 | 3,428 |
| Same LTO archive with ARM64 XZ filter | 171,792 | 67,980 | 130,200 | 61,216 | 60,376 | 1,732 | 5,160 |

Only the package compression changes in the last row. Reducing the filtered dictionary to 256 KiB retained the same size. XZ reports 1 MiB decoder memory and minimum version 5.4.0. The unfiltered control is a fallback for older decoders.

## Reproduction

- Candidate is Raspberry Pi 3 Model B, 64-bit Raspberry Pi OS with Debian 13 ARM64 userland, generic AArch64 Linux PIE. Cached sysroot uses Debian GLIBC 2.41-12+rpt2+deb13u6, GCC 14 headers and SDL 3.2.10 headers. No board connection required for these measurements.
- Amber8 e48321b5dc4aea0d54a7d4bd370387fb39b711d3 had local ARM64 setup changes in Makefile, README, standard benchmark runner, testing guide and Pi tooling including mk/arm64.mk. The game uses its own vendored headers and SDL input adapter.
- External Sound Rescue 23687e00a537cb7ec19763a08e41ab80ba44fa37 had modified Makefile, PORTING, README, ROADMAP, controller, lake, main, rescue, rescue_coast, tests and Mac packaging script, plus untracked vendor/amber8/backends. Freeze the working copy first. A clean checkout differs. The SHA-256 of the input list is `fa4b703db8f77cef6cf358f3e1b1d7c63b20fb68010d2de6844fd43a1e295d6b`. Generate it from the game root with the following commands.

```sh
(find src vendor/amber8/include vendor/amber8/backends tests -type f | LC_ALL=C sort | xargs shasum -a 256
 shasum -a 256 Makefile LICENSE) | shasum -a 256
```

Compile only src/main.cpp with Apple Clang 21.0.0 (clang-2100.4.1.1), using the ARM64 sysroot and include order from mk/arm64.mk. Replace project includes with src, vendor/amber8/include and vendor/amber8/backends. Use C++17, -D_REENTRANT and -fPIE. Link as for the ARM64 showroom using LLD 22.0.0, keeping RELRO and immediate binding. Add `-ffunction-sections -fdata-sections` and linker `--gc-sections` in row three, then `-flto` and linker `--lto-O2` in row four. Link each variant again with `--strip-all`. Use XZ Utils 5.8.4 with `xz -9e -T1 -c`.

Package with Python tarfile USTAR, zero timestamps and IDs, empty user and group names, default record padding. In order, add manifest.json and LICENSE (0644) and the stripped sound-rescue ELF (0755). The game and all vendored license files were byte-identical, so include one copy. Use compact JSON without a final newline, substituting the lowercase ELF digest.

```json
{"name":"sound-rescue","version":"1.0.0-rc.1","target":"aarch64-linux-gnu","requires":["SDL3"],"sha256":"<digest>"}
```

Recompress that same tar with `xz -T1 --arm64 --lzma2=preset=9e,dict=256KiB -c`. SHA-256 of the result is `2e77de2fea18cb797d4888f84ab3aa0856e402090bc583369d3dc3434465d41d`. Local scripts, input hashes, maps and outputs are under build/compact-games. The frozen external source is temporary. Preserve the matching consumer revision separately to reproduce after cleanup.

## Interpretation and limits

- The LTO map shows 86,536 bytes of machine code in .text. Selected symbols include draw (25,468), panorama generation (13,432), Game::advance (7,708) and main (5,852 including inlined host work). Display effects cannot be isolated reliably after inlining. Read-only data totals 12,328 bytes including 4,517 bytes of merged strings and 4,628 bytes across three font tables. The current canopy uses a 103-byte sprite with separate procedural details. The earlier nine-color grid has changed. These sizes do not predict compressed savings.
- The archive includes compiled assets, metadata, tar framing, SHA-256 and XZ CRC64. Sender authentication, final RNET framing and any required extra game data remain undecided. Radio overhead, retries and transfer time are separate. The loader, SDL3, libc, libm, libgcc_s and libstdc++ must already be available. The cached SDL came from a separate prefix. Installed footprint and any required device updates remain unmeasured. No shared host was added.
- All four ordinary packages matched across two builds. Decompression recovered identical ELF bytes. On macOS ARM64 the external gameplay suite passed under all four corresponding profiles using Darwin dead stripping. A separate harness explicitly set both display modes and compared 11 post-effect frames per mode at ticks 0 through 900 in steps of 90 at 60 Hz. All profiles matched byte for byte. Both default smoke commands alone would skip Old School.
- No ARM64 Linux execution, emulation, physical Pi gameplay, RSS, frame timing, SDL presentation or transfer was tested. Verify those before treating the provisional fit as distribution readiness. No Amber8 drawing changes were made.
