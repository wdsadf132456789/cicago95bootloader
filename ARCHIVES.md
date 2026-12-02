# Release archive format catalog

This file is the canonical checklist for Chicago-95 release archives. If you
want to add another compression format, compare the list below with the
`v0.1.5.2` release assets first — that release is the reference for what the
project considers a complete archive set:

- <https://github.com/wdsadf132456789/cicago95bootloader/releases/tag/v0.1.5.2>

The generator is `release_archives.rs`; `release.sh` stages the portable tree
and calls it. Every produced file is covered by `SHA256SUMS`, `B2SUMS`,
`B3SUMS` and `MANIFEST.tsv`.

Each format/level is emitted exactly once. There are deliberately no alias
names (for example no separate `-bzip3-8m`, `-lzma2`, `-lzahc` or `-lzw`
copies) because those would be byte-identical duplicates.

## Required formats

### Tar variants

| Codec / level | Generated suffix | `v0.1.5.2` asset example | Tool |
|---|---|---|---|
| plain tar | `.tar` | `source.tar` | `tar` |
| gzip -9 | `.tar.gz` | `source.tar.gz` | `gzip` |
| gzip -1 | `-gzip-1.tar.gz` | — | `gzip` |
| bzip2 -9 | `.tar.bz2` | `source.tarbz2` | `bzip2` |
| bzip2 -1 | `-bzip2-1.tar.bz2` | — | `bzip2` |
| bzip3, 8 MiB blocks | `.tar.bz3` | `source.tarbz3` | `bzip3` |
| brotli q11 | `.tar.br` | `source.tarbr` | `brotli` |
| brotli q9 | `-brotli-q9.tar.br` | `source-brotli-q9.tarbr` | `brotli` |
| brotli q5 | `-brotli-q5.tar.br` | — | `brotli` |
| brotli q0 | `-brotli-q0.tar.br` | — | `brotli` |
| xz -9 | `.tar.xz` | `source.tarxz` | `xz` |
| xz -9e | `-xz-9e.tar.xz` | — | `xz` |
| xz -0 | `.tar.fast.xz` | — | `xz` |
| LZMA | `.tar.lzma` | `source.tarlzma` | `xz --format=lzma` |
| lzip -9 | `.tar.lz` | `source.tarlz` | `lzip` |
| lzip -1 | `-lzip-1.tar.lz` | — | `lzip` |
| lzop -9 | `.tar.lzo` | `source.tarlzo` | `lzop` |
| LZ4 HC 9 | `.tar.lz4` | `source.tarlz4` | `lz4` |
| LZ4 HC 12 | `-lz4-hc12.tar.lz4` | — | `lz4` |
| LZ4 fast | `-lz4-fast.tar.lz4` | `source-lz4-fast.tarlz4` | `lz4` |
| zstd -12 | `.tar.zst` | `source.tarzst` | `zstd` |
| zstd -19 ultra | `-zstd-ultra.tar.zst` | `source-zstd-ultra.tarzst` | `zstd` |
| zstd -22 ultra | `-zstd-22.tar.zst` | — | `zstd` |
| zstd -1 | `.tar.fast.zst` | — | `zstd` |
| compress / LZW | `.tar.Z` | `source-lzw.tarz` | `ncompress` |
| Snappy framing2 | `.tar.sz` | `source.tarsz` | `snzip` (AUR) |
| Snappy raw | `-snappy-raw.tar.sz` | — | `snzip` (AUR) |
| Snappy Hadoop | `-snappy-hadoop.tar.sz` | — | `snzip` (AUR) |
| Snappy framing v1 | `-snappy-framing.tar.sz` | — | `snzip` (AUR) |
| raw DEFLATE -9 | `.tar.deflate` | `source.tardeflate` | `python3` + `zlib` |
| lrzip -L9 (LZMA) | `.tar.lrz` | `source.tarlrz` | `lrzip` |
| lrzip + zpaq | `-lrzip-zpaq.tar.lrz` | — | `lrzip` |
| lrzip + bzip2 | `-lrzip-bzip2.tar.lrz` | — | `lrzip` |
| lrzip + gzip | `-lrzip-gzip.tar.lrz` | — | `lrzip` |
| lrzip + LZO | `-lrzip-lzo.tar.lrz` | — | `lrzip` |
| LZFSE | `.tar.lzfse` | — | `lzfse` (AUR) |
| Lizard -49 | `.tar.lizard` | — | `lizard` (AUR) |
| rzip -9 | `.tar.rz` | — | `rzip` (AUR) |

### CPIO variants

| Codec | Generated suffix | `v0.1.5.2` asset example |
|---|---|---|
| plain cpio (newc) | `.cpio` | — |
| gzip | `.cpio.gz` | `source.cpio.gz` |
| bzip2 | `.cpio.bz2` | — |
| bzip3 | `.cpio.bz3` | — |
| xz | `.cpio.xz` | `source.cpio.xz` |
| zstd | `.cpio.zst` | `source.cpio.zst` |
| LZ4 | `.cpio.lz4` | — |
| brotli | `.cpio.br` | — |
| lzip | `.cpio.lz` | — |
| lzop | `.cpio.lzo` | — |
| LZMA | `.cpio.lzma` | — |
| Snappy | `.cpio.sz` | — |
| raw DEFLATE | `.cpio.deflate` | — |
| compress / LZW | `.cpio.Z` | — |
| lrzip | `.cpio.lrz` | — |
| LZFSE | `.cpio.lzfse` | — |
| Lizard | `.cpio.lizard` | — |
| rzip | `.cpio.rz` | — |

### 7z method variants

All use `-mx=9` over the uncompressed staging tar.

| Method | Generated suffix | `v0.1.5.2` asset example |
|---|---|---|
| LZMA2 | `.7z` | `source-lzma2.7z` |
| LZMA | `-lzma.7z` | — |
| LZMA, 64 MiB dictionary | `-lz77-lzma.7z` | `source-lz77-lzma.7z` |
| PPMd | `-ppmd.7z` | `source-ppmd.7z` |
| Deflate | `-deflate.7z` | — |
| Deflate64 | `-deflate64.7z` | — |
| BZip2 | `-bzip2.7z` | — |
| Copy / store | `-store.7z` | — |

### Whole-directory archives

| Format | Generated suffix | `v0.1.5.2` asset example | Tool |
|---|---|---|---|
| ZIP deflate -9 | `.zip` | `source.zip` | `zip` |
| ZIP BZip2 | `-zip-bzip2.zip` | — | `7z` |
| ZIP LZMA | `-zip-lzma.zip` | — | `7z` |
| ZIP PPMd | `-zip-ppmd.zip` | — | `7z` |
| ZIP Deflate64 | `-zip-deflate64.zip` | — | `7z` |
| ZIP store | `-zip-store.zip` | — | `7z` |
| RAR -m5 (best) | `.rar` | `source.rar` | `rar` (AUR) |
| RAR -m0 (store) | `-rar-m0.rar` | — | `rar` (AUR) |
| RAR -m1 (fastest) | `-rar-m1.rar` | — | `rar` (AUR) |
| RAR -m3 (normal) | `-rar-m3.rar` | — | `rar` (AUR) |
| ZPAQ -m5 | `.zpaq` | `source.zpaq` | `zpaq` (AUR) |
| ZPAQ -m0 | `-zpaq-m0.zpaq` | — | `zpaq` (AUR) |
| ZPAQ -m1 | `-zpaq-m1.zpaq` | — | `zpaq` (AUR) |
| ZPAQ -m3 | `-zpaq-m3.zpaq` | — | `zpaq` (AUR) |

### Standalone BIOS image

The 1 GB raw BIOS image is never stored uncompressed in the portable bundle;
these standalone compressed images ship instead.

| Codec | Generated suffix |
|---|---|
| zstd -3 | `-bios.bin.zst` |
| xz -1 | `-bios.bin.xz` |
| brotli q5 | `-bios.bin.br` |
| LZ4 -1 | `-bios.bin.lz4` |

## Codecs that are intentionally not used

- `lzham` — the AUR package builds a library only and exposes no command-line
  compressor, so it cannot produce a release archive here.
- `pigz`, `pbzip2`, `lbzip2`, `pixz`, `plzip` — parallel reimplementations of
  formats already covered above; they would only duplicate existing files.
- `bsc` in the AUR is the Bluespec Haskell compiler, not the block-sorting
  compressor.
- `lzbench` is a benchmark tool; `nanozip`, `zcm`, `zling` and `density` are
  not packaged for this system.

## Adding a new format

1. Add the codec to `makedepends` in `PKGBUILD` (AUR tools go in
   `optdepends`).
2. Emit it from `release_archives.rs`; use `try_emit()` for stream codecs,
   `try_sevenz()` / `try_zip_method()` for 7z and ZIP methods,
   `try_lrzip()` for lrzip backends, or `try_dir_archive()` for
   whole-directory archivers. Missing optional tools must only warn.
3. Make sure the suffix is unique: no second alias for the same codec and
   level.
4. Add the suffix to `RELEASE_NOTES.txt` in `release.sh` and to this catalog.
5. Refresh all source checksums with `makepkg -g`, update `b3sums`,
   regenerate `.SRCINFO`, then verify with `makepkg --check -f`.
6. Add a row here and an entry under `Unreleased` in `CHANGELOG.md`.
