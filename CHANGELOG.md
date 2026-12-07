# Changelog

All notable changes to the Chicago-95 / BrainFS Bootloader are tracked here.
Format follows [Keep a Changelog](https://keepachangelog.com/).

## [Unreleased]

### Added
- New AUR codecs: LZFSE (`.tar.lzfse`), Lizard (`.tar.lizard`) and rzip
  (`.tar.rz`), including matching `.cpio` variants.
- Full CPIO parity: plain `.cpio`, bz3, lzo, lzma, Snappy, raw DEFLATE, LZW,
  lrzip, LZFSE, Lizard and rzip outputs.
- Compression-level variants for gzip, bzip2, brotli, xz, lzip, LZ4 and zstd,
  including zstd `-22 --ultra` and xz `-9e`.
- Snappy raw, Hadoop-Snappy and framing v1 variants alongside framing2.
- lrzip backends: zpaq, bzip2, gzip and LZO in addition to the default LZMA.
- 7z Deflate64 and Copy/store methods; ZIP BZip2, LZMA, PPMd, Deflate64 and
  store methods; RAR `-m0/-m1/-m3` levels; ZPAQ `-m0/-m1/-m3` levels.

### Changed
- Removed byte-identical alias archives (`-bzip3-8m`, `-lzma2`, `-lzahc`,
  `-lzw`) so every emitted format/level appears exactly once.
- `ARCHIVES.md` and `RELEASE_NOTES.txt` list every current format and explain
  which codecs are intentionally excluded (for example `lzham`, which has no
  command-line compressor).
- PKGBUILD now lists the codec/tooling packages it actually needs as real
  `depends`/`makedepends` (including `lzfse`, `lizard` and `rzip`), rather
  than hiding them in `optdepends`.
- Relicensed the project from MIT to GPL-3.0-or-later. The “or later” option
  also permits a future GPLv4 if one is published.
- GCC builds now use `-O3` with a broad set of aggressive optimization flags,
  and the release helper is compiled with equivalent optimized settings.

### Fixed
- UEFI loader now discovers the ACPI RSDP through the firmware configuration
  table and publishes it in `boot_info_t` (legacy BIOS fallback still works).
  It also validates ELF/module ranges more strictly, caps module descriptors at
  `BOOT_MODULE_MAX`, rejects kernel segments outside the reserved image window,
  and retries `ExitBootServices` with a fresh memory-map key if firmware
  invalidates the first one.
- `release.sh` now compiles `release_manifest` and `release_archives` into a
  temporary helper directory when only their sources are present, so it works
  directly from a source checkout without prebuilt binaries.
- `release.sh` clears its previous archive outputs before rebuilding, so a
  second run into the same directory no longer fails when a compressor such as
  `lrzip` refuses to overwrite an existing file.

## [0.1.5.3-5] - 2026-12-01

### Added
- Arch Linux `PKGBUILD`, generated `.SRCINFO`, and a `.install` script that
  installs the complete source/artifact bundle under `/usr/share/chicago95`.
- `release_manifest.c`: a small C helper that writes and verifies a TSV
  manifest with file size, CRC-32 and FNV-1a 64 values.
- `release_archives.rs`: a std-only Rust orchestrator that builds every release
  archive format and writes `SHA256SUMS`, `B2SUMS`, `B3SUMS` and `MANIFEST.tsv`.
- `ARCHIVES.md`: canonical archive-format catalog, keyed to the `v0.1.5.2`
  release assets, with a checklist for adding another codec.
- Source verification with `cksum`, `md5`, `sha1`, `sha224`, `sha256`,
  `sha384`, `sha512`, `b2sum` and explicit BLAKE3 checking via `b3sum` in
  `check()` (makepkg has no native `b3sums` array yet).
- Multi-format release archives: tar variants (zstd 1/12/19-ultra, xz 0/9,
  lzma, lzma2, gzip, bzip2, bzip3, brotli 9/11, lzip, lzop, lz4 hc/fast,
  LZW, Snappy, raw DEFLATE, lrzip), cpio variants (gz, bz2, xz, zst, lz4,
  br, lz), 7z method variants (LZMA2, LZMA, PPMd, Deflate, BZip2), zip, rar,
  zpaq, and standalone compressed BIOS images.
- `/usr/bin/chicago95-release-archives` wrapper for regenerating archives from
  an installed package.

### Changed
- `release.sh` now stages a portable tree and delegates codec selection to the
  Rust helper; missing optional AUR codecs are skipped with a warning.
- Package compression is explicitly `zstd -15 -T0` via `PKGEXT`.
- README documents the package layout, the archive catalog, and AUR codec
  requirements (`paru -S rar zpaq snzip`).

### Fixed
- PPMd 7z creation no longer passes an unsupported `-mem` switch.
- Local helper sources are copied into the extracted source tree so the staged
  archives contain the exact tools used to build them.
- Documentation and license files are installed into explicit directories,
  avoiding `install: target ... No such file or directory` during `package()`.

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
