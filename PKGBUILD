# Maintainer: wdsadf132456789 <https://github.com/wdsadf132456789>
# Packaging note: BLAKE3 (`b3sums`) is not yet a native makepkg integrity
# array, so it is duplicated here for tooling that understands it and is
# verified explicitly in check() with the `b3sum` binary from [extra].

pkgname=chicago95-bootloader
pkgver=0.1.5.2
pkgrel=3
pkgdesc='Chicago-95 / BrainFS bare-metal x86_64 bootloader, kernel, security suite and shell (BETA)'
arch=('x86_64')
url='https://github.com/wdsadf132456789/cicago95bootloader'
license=('MIT')
install=chicago95-bootloader.install

# The installed tree is a complete source+artifact bundle; release.sh needs
# the compressor binaries to regenerate the full set of release archives.
# rar, zpaq, snzip, lzfse, lizard and rzip are AUR packages
# (paru -S rar zpaq snzip lzfse lizard rzip); the Rust helper skips any
# missing codec instead of failing the build.
depends=('bash' 'coreutils' 'tar' 'cpio' '7zip' 'zstd' 'xz' 'gzip' 'bzip2'
         'bzip3' 'brotli' 'lzip' 'lrzip' 'lzop' 'lz4' 'zip' 'ncompress'
         'python3')
makedepends=('cmake' 'gcc' 'binutils' 'gcc-multilib' 'nasm' 'python3'
             'dosfstools' 'mtools' 'rust' 'b3sum' '7zip' 'zstd' 'xz'
             'gzip' 'bzip2' 'bzip3' 'brotli' 'lzip' 'lrzip' 'lzop' 'lz4'
             'zip' 'ncompress' 'cpio')
optdepends=('rar: RAR release archive (AUR)'
            'zpaq: ZPAQ release archive (AUR)'
            'snzip: Snappy .tar.sz release archive (AUR)'
            'lzfse: LZFSE release archive (AUR)'
            'lizard: Lizard release archive (AUR)'
            'rzip: rzip long-distance release archive (AUR)'
            'qemu: boot the generated images in a virtual machine'
            'ovmf: UEFI firmware for qemu'
            'b3sum: verify B3SUMS checksum files'
            'cmake: rebuild the images from the installed sources'
            'gcc-multilib: rebuild the 32-bit stage2 from source'
            'nasm: rebuild stage1/stage2 assembly from source'
            'rust: rebuild release_archives from source')

# Freestanding boot code must not receive the distro CFLAGS/LDFLAGS/MAKEFLAGS.
options=('!buildflags' '!makeflags' '!strip' '!debug')

# Prefer zstd for the resulting .pkg.tar.zst (overrides makepkg.conf defaults).
PKGEXT='.pkg.tar.zst'
COMPRESSZST=(zstd -c -q -T0 -15 -)

_srcname="cicago95bootloader-${pkgver}"
source=(
    "${pkgname}-${pkgver}.tar.gz::${url}/archive/refs/tags/v${pkgver}.tar.gz"
    'release.sh'
    'release_manifest.c'
    'release_archives.rs'
    'chicago95-bootloader.install'
    'ARCHIVES.md'
)

cksums=('1586155101'
        '3246062585'
        '1469126791'
        '309362134'
        '2679259993'
        '3951346682')
md5sums=('df8dddd71b460a537a52e9fb7b501016'
         '1064c6ab7ac6342e0b1b46537057626f'
         '62de608ae17b5f48404faf024d315166'
         'd33737328579cec3865463fe3b430271'
         'd861e15ff97db75386b2249afa57c83e'
         '43067688ad66a732001088f2104e22b9')
sha1sums=('a4b552d203678933c2ab7402f350835f3651faed'
          '9640063c230da237e021b96841d5abbcffda4898'
          'c8441f9e9111aaeca1220ff5646cbe3560381670'
          '0856b84e1b9523d008e2b159c961b7dbb8bd265d'
          '65ca422e5ed157296ac5feaef8ad909dd6948e1c'
          'c5af1549975a9e98b404c50fc1fc9df238b55634')
sha224sums=('16a906fee80d2f928008b4e0c612e619b1a2e4faff2a1a0ffd16eeff'
            '278eb19af64d0edcb38b177309c602b8d9d9e66be8538598b32d1b0f'
            '87e9a0b59e133e3d2978143506bef965c2db2a60a65bc7d078145e32'
            '27eb55baf09aa122b5263c9960fdd23be5e04140c459b8554e4ed37a'
            'e7eff1e5cc154dc6c4be799d7f1fb52cca3b0eb4433c203bbce4bc31'
            'bd87e8ae61827f8f4c6f8f4280872f1e452256d848517e2f671bb234')
sha256sums=('b64598979e289d9ee1b08b6b4f71fd61f4cf038a3fa0f966e97fbbbdabaeed75'
            'ef26992029554132099c0f8199dbb0d7058518af476de97e0b0ed4f80eb0df73'
            '7561e839a86a6ca1e10a06d6af78d56424fe870bdc1e066e5c5f78e3f50ed345'
            'f75cbbff2c9d6f24a19c359aa94ce8e1e857087e80c5ce496bc2d28d937b1077'
            'fcfe26239459e9022ab3c5fe509d6dfcdc551b27031cb947eb964d56f5f52a21'
            '7d0a689869074a8b66d20161fee1a5b6a731750e39a67ee116abbe94b5b684d8')
sha384sums=('068c0c0cc5315f138318e562e285fc6435fb023aec6400f3ad1eb22a4a66e21d0159697cd74941103559a7b1dbbbb12e'
            '0be9e978531dca6e6f63fdbd6601112464f326da2f6080a79a6c52e843e8ac7bf71b4e197652e802b0d5c6074298bdf3'
            '934d1c3e5f57b4488d93146af24cc81e39384b5d200ed96d249b67999b818490b58da45c4dfe67a3c4e6ca860909ff49'
            '95bb1c1f4ac5681c4e3b55f10e2f47935653c501c20fe9ac2dafba58669ee057c3eec83b164e4eb141fb7ec65a5218a1'
            '8f082f559827ad42beecfa9e437413dad5fb27db942cba213c4ae08ae9136d0b42d5bb624d58a8388cc6f1b2d717dfbc'
            '2cea5014fd81b6b091894ec29bdadc2b7fdc16c549299edbb275564af6b7cdc05cd3eb507d2a91c6f5fd384ab483cef2')
sha512sums=('b3fc962cc952bf3a2ea88a1545eb8b259912c3191f8462115fa62ec8c24bfc5aa69b54428da428dfa61c38a1f7012bf414ae9a7ca12f216e97b3c79eb752cc44'
            '5f042f23c5936a0c9ebf01c25d376676d3bd4f505e61f589450d9e761deaa1a4f9674b64bfba75d49ac7c2be4fa1779f5c561e28a2409b1219e398b6fc72142c'
            'e769cc81eb51ea2a76496bc4aacbf7a10f0fccc04f9bc87126db83f77b4d00b8a1c46f197fd36890294d781919d8077b75919d31ebbd4ba817d7e783f5fa16f7'
            'c0a773003afc115f2c63608305b07e653844f3cc7bfab3fd9de5e8812fd9e4d97d4f9b1b8e3302fbfc68b7c3f03a9c48cd683284ba7288a9c271306b0fc622e5'
            'e2370fa550009d24e355bf434efa66d41583881bcd0890c5f226b2c01587762405780b7b4fa4cf45a7422beb6e358036696cb0c0ecc02011c7f9c80c7ca8f950'
            '89f02c8db585581edb3997863efae3424da1e6fc69b580dedae751fa85fa044deda765ccf3c3cc4b02992821605a6ef3118b003d2e4bb73414403a9b2cd8438c')
b2sums=('aa85dcb52df80aeed19b5dcd5f3bf417f237afeb9593bc0cef8b6efc84cb2b8927c5b00041b87db8815630fb20ef507d767c0c4234ab5ae57aa14a978eca25d0'
        '5fb4d172e827182f279fe88fb88b1b8677239b6ad9f76ab74341c5875a25f8e386525d59fea948cccdc8d1e96e0996bc5c6670c3b58ccc64ce5eb244203274eb'
        '65061ad399169bf8b53c7ae00225a2160831b46fa792bf97e08c990f461e4326aa3365d7c1924b1337edf18d0702c4543dbf4520b7ce0f254e4f729324d390b7'
        'ffbf9896d3d3cc6ef4642f7dc4ac01adb1bc8dfbd64e334c26afa49cb9d03dd9e8db1931f4b2bcc518b43607eac92f19e74341f9ba32327fbed5186a73770aa8'
        'e196a0189e3859346ff20d099e2ca0d6d358e8bbc424027e8f6e33ea4e469e3ea6249a1eea3d29ee90bc412b038f339c9b43ff7e9f7bafffcaa78fe0f96b2779'
        'b9384dfdee33fb4a7011eb881048706436f78717553d83ac7bf1b4a86c934688de4721699ec3708a9996647fd50ba979ab142350414a60c3a4beb7d96ebb8661')
b3sums=('cd0e5d8de2d0357dda7b1995abd8a991f40747d303116d28c75c04365aea4308'
        'ed514435c20b448a37ac5ca471118438a3a5467a94d19879598472cbd280495d'
        '43d4776a314eb616f9129befc93ce8754b30989946875659e7a1b5b1cd479e89'
        'cd2ad8694124a6f186d6cbcb09d4eed341c2a8a3e151bd47f76cedd69e74f717'
        'ba8ca2ede795b983a5360e350aff4cde00e91217f4a2ffcb60679643cc096c3e'
        'efbb24513f38fe36112a9f280a4d01a4ba5f65da525f4f4189477abdb8ffbacb')

prepare() {
    # Helper files live beside the PKGBUILD; put them in the extracted tree so
    # release.sh can be run from either the build dir or the installed tree.
    install -m755 "$srcdir/release.sh" "$srcdir/$_srcname/tools/release.sh"
    install -m644 "$srcdir/release_manifest.c" "$srcdir/$_srcname/tools/release_manifest.c"
    install -m644 "$srcdir/release_archives.rs" "$srcdir/$_srcname/tools/release_archives.rs"
    install -m755 "$srcdir/release.sh" "$srcdir/$_srcname/release.sh"
    install -m644 "$srcdir/ARCHIVES.md" "$srcdir/$_srcname/ARCHIVES.md"

    # Rebuilding the kernel is deterministic; make sure no stale objects remain.
    make -C "$srcdir/$_srcname/kernel" clean
}

build() {
    cd "$_srcname"

    # Stage2 needs a 32-bit GCC multilib toolchain, kernel uses -mcmodel=kernel.
    msg 'Building kernel (ELF + raw binary)'
    make -C kernel

    msg 'Configuring and building BIOS + UEFI images with CMake'
    cmake -S . -B build-cmake -DBUILD_KERNEL=OFF -DCMAKE_BUILD_TYPE=Release
    cmake --build build-cmake --target all -- -j"$(nproc)"

    msg 'Building release helpers (C manifest + Rust archive builder)'
    gcc -std=c11 -O2 -Wall -Wextra -o build-cmake/release_manifest \
        tools/release_manifest.c
    rustc --edition 2021 -O -o build-cmake/release_archives \
        tools/release_archives.rs

    msg 'Creating multi-format release archives'
    CHICAGO95_HELPER_DIR="$PWD/build-cmake" \
        bash tools/release.sh "$PWD" "$PWD/build-cmake" "$srcdir/release" "$pkgver"
}

check() {
    local f
    for f in \
        "$_srcname/build-cmake/chicago95.bin" \
        "$_srcname/build-cmake/chicago95-uefi.img" \
        "$_srcname/build-cmake/uefi/BOOTX64.EFI" \
        "$_srcname/kernel/build/kernel.elf" \
        "$srcdir/release/SHA256SUMS" \
        "$srcdir/release/B2SUMS" \
        "$srcdir/release/B3SUMS" \
        "$srcdir/release/MANIFEST.tsv"; do
        [[ -s "$f" ]] || error "missing or empty build artifact: $f"
    done

    # makepkg does not understand b3sums yet, so verify BLAKE3 by hand.
    if command -v b3sum >/dev/null 2>&1; then
        local i srcfile got
        for i in "${!source[@]}"; do
            srcfile=${source[$i]##*::}
            srcfile=${srcfile##*/}
            [[ -f "$srcdir/$srcfile" ]] || continue
            got=$(b3sum "$srcdir/$srcfile" | awk '{print $1}')
            [[ "$got" == "${b3sums[$i]}" ]] || \
                error "BLAKE3 mismatch for $srcfile"
        done
        msg 'BLAKE3 source checksums verified'
    else
        warning 'b3sum not installed; skipping BLAKE3 verification'
    fi

    msg 'Verifying generated release archives'
    ( cd "$srcdir/release" && sha256sum -c SHA256SUMS )
    ( cd "$srcdir/release" && b2sum -c B2SUMS )
    if command -v b3sum >/dev/null 2>&1; then
        ( cd "$srcdir/release" && b3sum -c B3SUMS )
    fi
    ( cd "$srcdir/release" && \
      "$srcdir/$_srcname/build-cmake/release_manifest" --verify MANIFEST.tsv )
}

package() {
    local destdir="$pkgdir/usr/share/chicago95"

    install -d "$destdir"/{images,kernel,firmware/stages,firmware/modules,src,tools,docs,releases}
    install -d "$pkgdir/usr/lib/chicago95" "$pkgdir/usr/bin"
    install -d "$pkgdir/usr/share/licenses/$pkgname"
    install -d "$pkgdir/usr/share/doc/$pkgname"

    # Boot media and kernel. cp -a keeps the 1 GB sparse image sparse.
    cp -a "$_srcname/build-cmake/chicago95.bin" "$destdir/images/"
    cp -a "$_srcname/build-cmake/chicago95-uefi.img" "$destdir/images/"
    cp -a "$_srcname/build-cmake/uefi/BOOTX64.EFI" "$destdir/images/"
    cp -a "$_srcname/kernel/build/kernel.elf" "$destdir/kernel/"
    cp -a "$_srcname/kernel/build/kernel.bin" "$destdir/kernel/"

    # Every stage binary and boot module.
    cp -a "$_srcname/build-cmake/bin/." "$destdir/firmware/stages/"
    cp -a "$_srcname/build-cmake/gen/modules/." "$destdir/firmware/modules/"

    # Full source tree (no local build output, no VCS metadata).
    tar -cf - \
        --exclude='./.git' \
        --exclude='./build' \
        --exclude='./build-cmake' \
        --exclude='./kernel/build' \
        -C "$_srcname" . | tar -xf - -C "$destdir/src"
    if [[ -f "$startdir/PKGBUILD" ]]; then
        install -m644 "$startdir/PKGBUILD" "$destdir/src/"
    fi
    if [[ -f "$startdir/.SRCINFO" ]]; then
        install -m644 "$startdir/.SRCINFO" "$destdir/src/"
    fi

    # Documentation and license.
    install -m644 "$_srcname/README.md" "$_srcname/README.BETA.md" \
                  "$_srcname/CHANGELOG.md" "$_srcname/DEBUG_REPORT.md" \
                  "$_srcname/ARCHIVES.md" \
                  "$pkgdir/usr/share/doc/$pkgname/"
    install -m644 "$_srcname/LICENSE" \
                  "$pkgdir/usr/share/licenses/$pkgname/LICENSE"

    # Multi-format archives and their checksum manifests.
    cp -a "$srcdir/release/." "$destdir/releases/"

    # Helper programs and a convenient wrapper for regenerating archives.
    install -m755 "$_srcname/tools/release.sh" "$pkgdir/usr/lib/chicago95/release.sh"
    install -m755 "$_srcname/build-cmake/release_manifest" \
                 "$_srcname/build-cmake/release_archives" "$pkgdir/usr/lib/chicago95/"
    printf '#!/usr/bin/env bash\nexec /usr/lib/chicago95/release.sh "$@"\n' \
        > "$pkgdir/usr/bin/chicago95-release-archives"
    chmod 755 "$pkgdir/usr/bin/chicago95-release-archives"
}
