# Release archive format catalog

This file is the canonical checklist for Chicago-95 release archives. If you
want to add another compression format, compare the list below with the
`v0.1.5.2` release assets first — that release is the reference for what the
project considers a complete archive set:

- <https://github.com/wdsadf132456789/cicago95bootloader/releases/tag/v0.1.5.2>

The generator is `release_archives.rs`; `release.sh` stages the portable tree
and calls it. Every produced file is covered by `SHA256SUMS`, `B2SUMS`,
`B3SUMS` and `MANIFEST.tsv`.

## Required formats

### Tar variants

| Codec / level | Generated suffix | `v0.1.5.2` asset example | Tool |
|---|---|---|---|
| plain tar | `.tar` | `source.tar` | `tar` |
| gzip -9 | `.tar.gz` | `source.tar.gz` | `gzip` |
| bzip2 -9 | `.tar.bz2` | `source.tarbz2` | `bzip2` |
| bzip3, 8 MiB blocks | `.tar.bz3` | `source.tarbz3`, `source-bzip3-8m.tarbz3` | `bzip3` |
| brotli q11 | `.tar.br` | `source.tarbr` | `brotli` |
| brotli q9 | `-brotli-q9.tar.br` | `source-brotli-q9.tarbr` | `brotli` |
| xz -9 | `.tar.xz` | `source.tarxz` | `xz` |
| xz -0 | `.tar.fast.xz` | — | `xz` |
| LZMA | `.tar.lzma` | `source.tarlzma` | `xz --format=lzma` |
| LZMA2 (xz container) | `.tar.lzma2` | `source.tarlzma2` | `xz` |
| lzip -9 | `.tar.lz` | `source.tarlz` | `lzip` |
| lzop -9 | `.tar.lzo` | `source.tarlzo` | `lzop` |
| LZ4 HC | `.tar.lz4` | `source.tarlz4`, `source-lzahc.tarlz4` | `lz4` |
| LZ4 fast | `-lz4-fast.tar.lz4` | `source-lz4-fast.tarlz4` | `lz4` |
| zstd -12 | `.tar.zst` | `source.tarzst` | `zstd` |
| zstd -19 ultra | `-zstd-ultra.tar.zst` | `source-zstd-ultra.tarzst` | `zstd` |
| zstd -1 | `.tar.fast.zst` | — | `zstd` |
| compress / LZW | `.tar.Z` | `source-lzw.tarz` | `ncompress` |
| Snappy framing | `.tar.sz` | `source.tarsz` | `snzip` (AUR) |
| raw DEFLATE -9 | `.tar.deflate` | `source.tardeflate` | `python3` + `zlib` |
| lrzip -L9 | `.tar.lrz` | `source.tarlrz` | `lrzip` |

### CPIO variants

| Codec | Generated suffix | `v0.1.5.2` asset example |
|---|---|---|
| gzip | `.cpio.gz` | `source.cpio.gz` |
| bzip2 | `.cpio.bz2` | — |
| xz | `.cpio.xz` | `source.cpio.xz` |
| zstd | `.cpio.zst` | `source.cpio.zst` |
| LZ4 | `.cpio.lz4` | — |
| brotli | `.cpio.br` | — |
| lzip | `.cpio.lz` | — |

### 7z method variants

All use `-mx=9` over the uncompressed staging tar.

| Method | Generated suffix | `v0.1.5.2` asset example |
|---|---|---|
| LZMA2 | `.7z` / `-lzma2.7z` | `source-lzma2.7z` |
| LZMA | `-lzma.7z` | — |
| LZMA, 64 MiB dictionary | `-lz77-lzma.7z` | `source-lz77-lzma.7z` |
| PPMd | `-ppmd.7z` | `source-ppmd.7z` |
| Deflate | `-deflate.7z` | — |
| BZip2 | `-bzip2.7z` | — |

### Whole-directory archives

| Format | Generated suffix | `v0.1.5.2` asset example | Tool |
|---|---|---|---|
| ZIP deflate -9 | `.zip` | `source.zip` | `zip` |
| RAR -m5 | `.rar` | `source.rar` | `rar` (AUR) |
| ZPAQ -m5 | `.zpaq` | `source.zpaq` | `zpaq` (AUR) |

### Standalone BIOS image

The 1 GB raw BIOS image is never stored uncompressed in the portable bundle;
these standalone compressed images ship instead.

| Codec | Generated suffix |
|---|---|
| zstd -3 | `-bios.bin.zst` |
| xz -1 | `-bios.bin.xz` |
| brotli q5 | `-bios.bin.br` |
| LZ4 -1 | `-bios.bin.lz4` |

## Adding a new format

1. Add the codec to `makedepends` in `PKGBUILD` (AUR tools go in `optdepends`).
2. Emit it from `tools/release_archives.rs`; use `try_emit()` for stream
   codecs, `try_sevenz()` for 7z methods, or `try_dir_archive()` for
   whole-directory archivers. Missing optional tools must only warn.
3. Add the suffix to `RELEASE_NOTES.txt` in `release.sh` and to this catalog.
4. Refresh all source checksums with `makepkg -g`, update `b3sums`, regenerate
   `.SRCINFO`, then verify with `makepkg --check -f`.
5. Add a row here and an entry under `Unreleased` in `CHANGELOG.md`.
