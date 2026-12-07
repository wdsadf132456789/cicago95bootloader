#!/usr/bin/env bash
# release.sh - stage a Chicago-95 release tree and build every archive format.
#
# Usage:
#   release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION
#
# SRC_DIR   unpacked source tree (CMakeLists.txt at its root)
# BUILD_DIR CMake out-of-source build directory with completed targets
# OUT_DIR   destination for archives and checksum files
# VERSION   release version string used in archive names
#
# The compiled helpers (release_manifest, release_archives) are looked up in
# CHICAGO95_HELPER_DIR when set, otherwise next to this script. If only the
# sources are present (for example when running straight from a checkout),
# they are compiled into a temporary helper directory automatically.

set -euo pipefail

SRC_DIR=${1:?usage: release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION}
BUILD_DIR=${2:?usage: release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION}
OUT_DIR=${3:?usage: release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION}
VERSION=${4:?usage: release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION}

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
HELPER_DIR=${CHICAGO95_HELPER_DIR:-$SCRIPT_DIR}
CLEAN_HELPERS=

find_helper_source() {
    local name=$1 dir
    for dir in "$SCRIPT_DIR" "$SCRIPT_DIR/tools"; do
        if [[ -f "$dir/$name" ]]; then
            printf '%s\n' "$dir/$name"
            return 0
        fi
    done
    return 1
}

need_helpers=0
for helper in release_manifest release_archives; do
    [[ -x "$HELPER_DIR/$helper" ]] || need_helpers=1
done

if [[ $need_helpers -eq 1 ]]; then
    manifest_src=$(find_helper_source release_manifest.c || true)
    archives_src=$(find_helper_source release_archives.rs || true)
    if [[ -z "$manifest_src" || -z "$archives_src" ]]; then
        echo "release.sh: missing helper: $HELPER_DIR/release_manifest" >&2
        echo "release.sh: missing helper: $HELPER_DIR/release_archives" >&2
        echo "release.sh: build them or set CHICAGO95_HELPER_DIR" >&2
        exit 1
    fi
    HELPER_DIR=$(mktemp -d "${TMPDIR:-/tmp}/chicago95-helpers.XXXXXX")
    CLEAN_HELPERS=$HELPER_DIR
    trap 'rm -rf -- "$CLEAN_HELPERS"' EXIT
    "${CC:-cc}" -std=c11 -O3 -march=x86-64 -mtune=generic -pipe \
        -fomit-frame-pointer -funroll-loops -fpeel-loops \
        -ftree-vectorize -ftree-slp-vectorize -fweb -frename-registers \
        -fivopts -fipa-cp-clone -fsplit-loops -funswitch-loops \
        -floop-interchange -floop-strip-mine -floop-block \
        -fgraphite-identity -fmerge-all-constants -fmodulo-sched \
        -fmodulo-sched-allow-regmoves -fno-semantic-interposition -fno-plt \
        -Wall -Wextra -o "$HELPER_DIR/release_manifest" "$manifest_src"
    "${RUSTC:-rustc}" --edition 2021 -C opt-level=3 -C target-cpu=x86-64 \
        -C codegen-units=1 -C strip=symbols \
        -o "$HELPER_DIR/release_archives" "$archives_src"
fi

mkdir -p "$OUT_DIR"
STAGE="$OUT_DIR/bundle"
rm -rf "$STAGE"
mkdir -p "$STAGE"

echo "==> Staging portable release tree"
# Copy sources without .git or local build output; the tarball supplies the
# canonical source layout, the copy below adds freshly built artifacts.
tar -cf - \
    --exclude='./.git' \
    --exclude='./build' \
    --exclude='./build-cmake' \
    --exclude='./kernel/build' \
    -C "$SRC_DIR" . | tar -xf - -C "$STAGE"

mkdir -p "$STAGE/tools"

mkdir -p "$STAGE/build-cmake" "$STAGE/kernel"
cp -a "$BUILD_DIR/bin" "$STAGE/build-cmake/"
cp -a "$BUILD_DIR/gen" "$STAGE/build-cmake/"
if [[ -d "$BUILD_DIR/uefi" ]]; then
    mkdir -p "$STAGE/build-cmake/uefi"
    cp -a "$BUILD_DIR/uefi/." "$STAGE/build-cmake/uefi/"
fi
cp -a "$BUILD_DIR/chicago95-uefi.img" "$STAGE/"
cp -a "$SRC_DIR/kernel/build" "$STAGE/kernel/"
cp -a "$HELPER_DIR/release_manifest" "$HELPER_DIR/release_archives" "$STAGE/tools/"

# The 1 GB raw BIOS image is deliberately not duplicated into the portable
# bundle.  It is distributed as two standalone compressed images below.
if [[ -f "$BUILD_DIR/chicago95.bin" ]]; then
    cat > "$STAGE/IMAGES.txt" <<EOF
Chicago-95 / BrainFS bootloader $VERSION

chicago95.bin          1 GB raw BIOS disk image (distributed compressed)
chicago95-uefi.img    64 MB FAT32 UEFI disk image
BOOTX64.EFI            standalone UEFI PE32+ application
kernel/build/kernel.elf   kernel payload used by both boot paths

Flash with: dd if=<image> of=/dev/sdX bs=4M status=progress conv=fsync
BETA SOFTWARE - see README.BETA.md before writing anything to real hardware.
EOF
fi

echo "==> Clearing previous release archives"
# Some compressors (lrzip, for example) refuse to overwrite an existing output.
# OUT_DIR is a dedicated release directory, so remove only files this script
# generates before rebuilding.
rm -f -- "$OUT_DIR"/chicago95-* \
         "$OUT_DIR"/SHA256SUMS "$OUT_DIR"/B2SUMS "$OUT_DIR"/B3SUMS \
         "$OUT_DIR"/MANIFEST.tsv "$OUT_DIR"/RELEASE_NOTES.txt

echo "==> Building multi-format archives"
"$HELPER_DIR/release_archives" \
    "$STAGE" "$OUT_DIR" "chicago95-$VERSION" \
    --bios-image "$BUILD_DIR/chicago95.bin" \
    --manifest-tool "$HELPER_DIR/release_manifest"

rm -rf "$STAGE"

cat > "$OUT_DIR/RELEASE_NOTES.txt" <<EOF
Chicago-95 / BrainFS bootloader $VERSION - release archives
==========================================================

Tar variants:
  .tar, .tar.gz (-gzip-1), .tar.bz2 (-bzip2-1), .tar.bz3, .tar.br
  (-brotli-q9, -q5, -q0), .tar.xz (-xz-9e, fast), .tar.lzma, .tar.lz
  (-lzip-1), .tar.lzo, .tar.lz4 (-lz4-hc12, -lz4-fast), .tar.zst
  (-zstd-ultra, -zstd-22, fast), .tar.Z, .tar.sz (Snappy framing2,
  -snappy-raw, -snappy-hadoop, -snappy-framing), .tar.deflate (raw
  DEFLATE), .tar.lrz (-lrzip-zpaq, -bzip2, -gzip, -lzo), .tar.lzfse,
  .tar.lizard, .tar.rz (rzip).

CPIO variants:
  .cpio, .cpio.gz, .cpio.bz2, .cpio.bz3, .cpio.xz, .cpio.zst,
  .cpio.lz4, .cpio.br, .cpio.lz, .cpio.lzo, .cpio.lzma, .cpio.sz,
  .cpio.deflate, .cpio.Z, .cpio.lrz, .cpio.lzfse, .cpio.lizard,
  .cpio.rz.

7z method variants:
  .7z (LZMA2), -lzma.7z, -lz77-lzma.7z, -ppmd.7z, -deflate.7z,
  -deflate64.7z, -bzip2.7z, -store.7z.

Whole-directory archives: .zip plus -zip-bzip2, -zip-lzma, -zip-ppmd,
  -zip-deflate64, -zip-store; .rar plus -rar-m0, -m1, -m3; .zpaq plus
  -zpaq-m0, -m1, -m3.
Standalone BIOS images: zstd, xz, brotli, lz4 variants.

Each codec/level is emitted once; duplicate aliases are intentionally not
produced. Missing optional compression tools (lzfse, lizard, rzip, rar,
zpaq, snzip) are skipped with a warning. The canonical format catalog is
ARCHIVES.md; compare it with the v0.1.5.2 release assets before adding
another codec.

Integrity files: SHA256SUMS, B2SUMS (BLAKE2b-512), B3SUMS (BLAKE3),
                 MANIFEST.tsv (size + CRC32 + FNV-1a 64, verify with
                 release_manifest --verify MANIFEST.tsv).

Verify with: sha256sum -c SHA256SUMS   (or b2sum -c B2SUMS / b3sum -c B3SUMS)
EOF

echo "==> Release archives written to $OUT_DIR"
