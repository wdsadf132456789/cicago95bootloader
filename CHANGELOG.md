# Changelog

All notable changes to the Chicago-95 / BrainFS Bootloader are tracked here.
Format follows [Keep a Changelog](https://keepachangelog.com/).

## [Unreleased]

## [0.1.5.2] - 2026-11-29

### Added
- Kernel shell commands `bootinfo` and `cmdline` for quick access to boot state.
- `dmesg [N]` now prints only the last N kernel messages.
- `ps` now reports all process slots with PPID, CR3, and remaining wake ticks.
- `mem` now reports kernel heap and file-cache usage.
- Release archives now include LZMA2, raw DEFLATE, LZ4HC, 7z-LZMA2, cpio,
  and alternate-compression-level variants.

### Changed
- Version strings updated to `0.1.5.2` in the kernel shell, stage2 shell, and documentation.
- UEFI loader requests ConsoleControl text mode before exiting boot services.
- PIC initialization now leaves only timer and keyboard IRQs unmasked.

### Fixed
- Kernel keyboard initialization now programs the i8042 command byte to enable
  IRQ1 and scancode translation, so QEMU keyboard input reaches the shell.
- Shell Ctrl+K and Ctrl+U line editing now erases the correct range and long
  input reports a truncation warning instead of silently overflowing.
- The kernel console formatter now supports zero padding and field width, so
  `dmesg` timestamps and aligned shell tables render correctly.
- Stage2 now fails with a clear error on AHCI-only controllers instead of
  hanging on a missing legacy ATA drive.

## [0.1.2-Alpha] - 2026-08-02

### Added
- Kernel shell memory-stream piping support (`|`) for chaining commands (e.g. `ps | grep R0`).
- Built-in text processing & filtering commands in Ring-0 kernel shell: `grep`, `head`, `tail`, `wc`.
- Full VFS file navigation and management commands: `pwd`, `cd`, `ls`, `cat`, `touch`, `mkdir`, `rm`, `write`, `echo`, `stat`.
- Kernel console output redirection support (`>` and `>>`) to VFS files.
- `uptime` kernel shell command displaying ticks, formatted uptime, and timer frequency.

### Changed
- Prompts now show active working directory (`chicago-95:<cwd>> `).
- Version bumped from `0.1.1-beta` to `0.1.2-Alpha` across README, kernel shell, and stage2 shell.

## [0.1.1-beta] - 2026-08-01

### Added
- `hyfetch` kernel shell command: same system info as `neofetch` but with the
  HyFetch pride-flag (rainbow) gradient on the Chicago skyline and footer bar.
- Interactive kernel build prompt (`make` now asks whether to compile the
  kernel, with a confirmation step) and a full CMake build system that
  reproduces the Makefile output byte-for-byte.

### Changed
- **CMake is now required before `make`.** Running `make` without configuring
  CMake first refuses to build and points the user at `cmake -S . -B build-cmake`
  (or `cmake .`). The original hand-written build is preserved as
  `Makefile.original`.
- Version bumped to 0.1.1-beta (README, kernel shell, stage-2 shell).
- Build instructions reorganized in README: CMake flow first, Makefile kept as
  the original/optional path.
- Removed an unused `cyan` variable in the kernel shell's fetch display.

## [0.1.0-beta]

### Added
- 100-stage x86_64 bare-metal boot chain (MBR -> stage 2 -> ELF64 loader ->
  kernel) with a BETA warning banner.
- Kernel: shell, dmesg ring buffer, btop monitor, process manager, syscalls,
  VFS, PCI/ATA/NVMe/xHCI/e1000/USB drivers, network stack.
- Boot manager (stages 5-100) with 61+ demo templates and a Winamp-style
  PC-speaker music player.
- `neofetch` shell command with ASCII Chicago skyline.
