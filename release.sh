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
# The compiled helpers (release_manifest, release_archives) are looked up next
# to this script, or in $CHICAGO95_HELPER_DIR when that is set.

set -euo pipefail

SRC_DIR=${1:?usage: release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION}
BUILD_DIR=${2:?usage: release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION}
OUT_DIR=${3:?usage: release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION}
VERSION=${4:?usage: release.sh SRC_DIR BUILD_DIR OUT_DIR VERSION}

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
HELPER_DIR=${CHICAGO95_HELPER_DIR:-$SCRIPT_DIR}

for helper in release_manifest release_archives; do
    if [[ ! -x "$HELPER_DIR/$helper" ]]; then
        echo "release.sh: missing helper: $HELPER_DIR/$helper" >&2
        exit 1
    fi
done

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
  .tar, .tar.gz, .tar.bz2, .tar.bz3 (-bzip3-8m), .tar.br,
  .tar.xz, .tar.fast.xz, .tar.lzma, .tar.lzma2, .tar.lz, .tar.lzo,
  .tar.lz4 (-lz4-fast, -lzahc), .tar.zst (-zstd-ultra, fast), .tar.Z
  (-lzw), .tar.sz (Snappy), .tar.deflate (raw DEFLATE), .tar.lrz
  (lrzip), plus brotli-q9 variants.

CPIO variants:
  .cpio.gz, .cpio.bz2, .cpio.xz, .cpio.zst, .cpio.lz4, .cpio.br, .cpio.lz

7z method variants:
  .7z, -lzma2.7z, -lzma.7z, -lz77-lzma.7z, -ppmd.7z, -deflate.7z,
  -bzip2.7z

Whole-directory archives: .zip, .rar, .zpaq
Standalone BIOS images: zstd, xz, brotli, lz4 variants.

Missing optional compression tools are skipped with a warning.
The canonical format catalog is ARCHIVES.md; compare it with the v0.1.5.2
release assets before adding another codec.

Integrity files: SHA256SUMS, B2SUMS (BLAKE2b-512), B3SUMS (BLAKE3),
                 MANIFEST.tsv (size + CRC32 + FNV-1a 64, verify with
                 release_manifest --verify MANIFEST.tsv).

Verify with: sha256sum -c SHA256SUMS   (or b2sum -c B2SUMS / b3sum -c B3SUMS)
EOF

echo "==> Release archives written to $OUT_DIR"
