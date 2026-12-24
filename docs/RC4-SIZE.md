# M6 size investigation

**Keep the performance build for gameplay.** The compact candidate fits the provisional download budget on both architectures. Its size-focused compiler settings cost substantial drawing time. An update for a known RC6 installation can preserve the exact M6 performance binary. First installation at that speed within 65,536 bytes remains unresolved.

This is a measurement exercise before M7. All changes were made in disposable copies of [the tested game](RC4-RESCUE.md). No new distribution format, runtime dependency or API was adopted.

## Where the extra bytes came from

Using the [same compact recipe](COMPACT-GAMES.md#m6-sound-rescue-size-comparison), change the headers first and then migrate the game host. Each row measures a complete compressed archive in bytes. The order matters because linking and compression interact.

| Build | ARM64 | ARMv6 |
|---|---:|---:|
| RC6 with Amber8 RC3 | 62,588 | 60,240 |
| RC6 manual host with M5 headers | 62,764 | 60,380 |
| M6 with Display and translated input | 67,912 | 65,492 |
| Header change alone | +176 | +140 |
| Host migration with those headers | +5,148 | +5,112 |

The migration accounts for 96.7% and 97.3% of the growth in this sequence. The migration includes the game adapter, window lifecycle, automatic renderer selection, error handling, recovery, input and presentation. Most of these are useful features. Artwork and game rules stayed fixed.

| Selected uncompressed ELF section changes from manual host to M6 | ARM64 | ARMv6 |
|---|---:|---:|
| Machine code | +6,684 | +8,724 |
| Dynamic symbols, strings, hash tables, linkage and relocations | +3,067 | +2,127 |
| Exception and unwind tables | +2,716 | +960 |
| Read-only data | +448 | +379 |

Linker map changes do not predict individual compressed savings. The ARM64 submission helper occupies 2,032 bytes of code, including inlined work. The generic event translator retains pointer mapping and variant handling even though the game calls it only for keyboard events.

## Standalone experiments

| Cumulative change | ARM64 | ARMv6 |
|---|---:|---:|
| M6 compact control | 67,912 | 65,492 |
| Translate keyboard events directly with the existing Amber8 key and modifier helpers | 66,960 | 64,300 |
| Use only the GNU dynamic symbol hash on these Linux targets | 66,664 | 64,100 |
| Omit ELF section headers and non-loadable section data from the transfer copy | 66,032 | 63,440 |
| Split XZ at the start of machine code and tune literal contexts | **64,820** | **62,904** |
| Savings from M6 | 3,092 | 2,588 |
| Remaining before RNET overhead | 716 | 2,632 |

The candidate recovers part of the increase. It still costs 2,232 and 2,664 bytes more than RC6 respectively. Keep the window check, key up/down, repeats, modifiers, Shift+Tab and F3 handling. No change to Display recovery, effects or dirty uploads. The candidate retains C++ exception support and unwind information. Save the original ELF for inspection because some tools require section headers. GNU hash support is a loader dependency. Without stripping section headers, the best tested split gave 65,536 and 63,604 bytes.

For the final row use the same tar contents and XZ 5.8.4, single threaded. Use LLVM objcopy with `--strip-sections` after recording the .text file offset. Compress the prefix as ordinary LZMA2 with preset 9e and 256 KiB dictionary. Start a second block at the ELF .text offset within the complete tar (47,808 and 26,952 bytes respectively). Use the appropriate ARM branch filter followed by the same LZMA2 preset with lp=2, pb=2 and lc=1 on ARM64 or lc=0 on ARMv6. Recompute offsets for each build. Tune compression alone on unchanged M6 and the same search reaches 66,696 and 64,952 bytes.

A full-frame-only upload experiment saved just 288 and 376 bytes while losing partial uploads. Suppressing asynchronous unwind tables reduces diagnostic coverage. Neither change is in the candidate. Applying the candidate approach to the regular -O2 game still produced 92,116 and 99,844 bytes.

## Verification

The test archives include compiled assets, license and manifest. Final transport and authentication overhead remains unknown. All candidates were local experiments. Temporary files and scripts are under `build/logs/m6/investigate/`.

- Native game tests, host controls and both smoke modes passed. The 57 PPM fixtures, 2,400 logical frames and 120 software readbacks across four output sizes matched M6.
- Both physical boards decoded the compact archives, verified the executable hash, ran the game smoke commands and passed a separate host test using SDL dummy video. The Pi 3 required the staged SDL3 libraries. No interactive playtest, HDMI, input latency or new Zero W timing trial.

- Repeated builds produced byte-identical candidate archives. A separate native comparison of 40,960 keyboard combinations matched key, action, modifiers and repeat state. The test covered 128 character codes and 512 scancode-derived values with all 16 Shift, Control, Alt and GUI combinations, press and release, with and without repeat.

### Physical Pi 3 with dummy video

The existing M6 replay harness measured 640×360 plain rendering to 1280×720 SDL 3.2.10 software output with VSync off. Three rounds rotated the order of the three builds. Each process drew 30 warm-up and 300 measured frames. Values are medians of three mean frame times in milliseconds. The last pair isolates CPU drawing. All scene endpoints matched. Power checks recorded only historical flags (0x50000).

| Scene | M6 -O2 | M6 compact | Candidate compact | Candidate vs compact | -O2 draw | Candidate draw |
|---|---:|---:|---:|---:|---:|---:|
| Clear flight | 11.42 | 12.96 | 12.96 | -0.02% | 2.08 | 3.61 |
| Rain | 14.70 | 19.05 | 19.05 | -0.03% | 5.27 | 9.62 |
| Fog | 23.10 | 44.24 | 44.35 | +0.24% | 13.63 | 34.84 |

The replay invokes submission directly. It skips game keyboard dispatch and adaptive pacing. Both compact harnesses produced identical compiler objects, with different linker settings. Their small timing differences cannot establish an input speedup. The performance build uses -O2 while both compact builds use -Oz and LTO. The comparison measures the combined build profiles. The compact drawing cost, especially in fog, rules out treating the small package as a proven replacement for the performance build.

## Updates for devices with RC6

For an existing installation, Zstandard 1.6.0 with `--ultra -22 -T1 --patch-from=RC6_ELF` compressed a USTAR containing the exact M6 -O2 executable from the DEB, license and manifest including both executable hashes. The package took **27,262 bytes on ARM64** and **25,408 on ARMv6**. Both archives decoded byte-for-byte on the Mac. Both physical boards also reproduced the matching tar digests with Zstandard 1.5.7. The Pi 3 used a temporary RC6 executable. The Zero W used the original game executable while it continued running.

This requires the matching architecture and exact RC6 executable, a compatible decoder and space for reconstruction. A version label alone is insufficient. Verify the base and final digests and authenticate the update before installation. No update was installed. These sizes exclude final RNET overhead. The patch cannot serve a fresh installation or a device with a different build.

**Recommendation for review.** Keep the performance build. Consider exact-base updates separately from fresh installs. For first installs, the next useful experiment is to optimize hot drawing functions for speed while leaving infrequent code optimized for size. Measure the complete package and the same scenes again before choosing a build profile.
