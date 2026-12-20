# Original Zero W build and deployment

Use the Mac for compilation. The test device runs 32-bit Raspberry Pi OS Trixie on ARMv6 with SDL3 installed. This workflow updates an existing Amber8 showroom service. It does not provision a blank SD card.

## First setup

Use Apple Clang, the LLVM `lld` driver, QEMU, device-tree tools (`fdtput`), cpio and Python 3.12 or newer. Make uses the local Emscripten SDK's LLVM linker when present. Otherwise put `lld` on PATH or set `PI_LLD` to its path. Homebrew packages for the extra tools include `lld`, `qemu` and `dtc`.

Run `make pi-setup` with the trusted Zero W online. SSH defaults to `zero@p-zero.local` with the existing Phosphor SSH key. Override `PI_HOST` and `PI_KEY` as needed. An empty `PI_KEY=` uses SSH configuration. The target needs BusyBox, g++, libc and SDL3 development files for this snapshot. The read-only setup copies system headers, startup objects, libraries, BusyBox, the kernel and board description into ignored `build/toolchains/pi-sysroot`. Recreate the snapshot after OS or library upgrades. Keep it local.

## Development loop

- `make -j3 pi` builds `build/pi/showroom` offline. Clang targets ARM1176JZF-S, ARM mode, VFP and the hard-float ABI. LLD links a Linux PIE with the Pi's C++ and SDL3 libraries.
- `make test-pi` builds and boots that executable offline in QEMU's `raspi0` machine. A disposable initramfs runs the SDL software checks, then verifies that Sound Rescue hovers and travels west. See `build/logs/qemu.log`. Only the copied device tree changes for the serial console and unsupported peripherals. The guest uses simulated time, no network and no persistent disk. Its timings do not predict hardware performance.
- `make deploy-pi` includes the build and QEMU test. SSH streams the tested executable to a temporary file beside the running showroom. The remote shell verifies SHA-256 and runs the dummy display test before replacing the executable. It keeps the previous version as `showroom-rescue.previous`, restarts the user service and verifies the live process hash. A failed restart or flight triggers rollback. No game source or build tools are sent.
- `make deploy-pi PI_FLIGHT=1` also stops the showroom briefly for a fullscreen flight trial on HDMI at the default 85% gameplay budget. Use `make deploy-pi PI_FLIGHT=compare` to run the same trial at 50% first, then 85%. Leave the keyboard idle during the trial. The service returns to the showroom afterward. Press **8** to open Sound Rescue.

Deployment expects an active `amber8-showroom.service` running `~/amber8.*/build/showroom-rescue`. Existing startup flags, scores and old build directories stay in place. Only one deployment can update the target at a time.
