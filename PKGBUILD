# Maintainer: wdsadf132456789 <https://github.com/wdsadf132456789>
# Packaging note: BLAKE3 (`b3sums`) is not yet a native makepkg integrity
# array, so it is duplicated here for tooling that understands it and is
# verified explicitly in check() with the `b3sum` binary from [extra].

pkgname=chicago95-bootloader
pkgver=0.1.5.2
pkgrel=1
pkgdesc='Chicago-95 / BrainFS bare-metal x86_64 bootloader, kernel, security suite and shell (BETA)'
arch=('x86_64')
url='https://github.com/wdsadf132456789/cicago95bootloader'
license=('MIT')
install=chicago95-bootloader.install

# The installed tree is a complete source+artifact bundle; release.sh needs
# the compressor binaries to be able to regenerate the multi-format archives.
depends=('bash' 'coreutils' 'tar' 'cpio' 'zstd' 'xz' 'gzip' 'bzip2' 'lz4' 'p7zip')
makedepends=('cmake' 'gcc' 'binutils' 'gcc-multilib' 'nasm' 'python3'
             'dosfstools' 'mtools' 'rust' 'b3sum' 'zstd' 'xz' 'gzip'
             'bzip2' 'lz4' 'p7zip' 'cpio')
optdepends=('qemu: boot the generated images in a virtual machine'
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
)

cksums=('1586155101'
        '808606170'
        '1469126791'
        '4239736338'
        '2679259993')
md5sums=('df8dddd71b460a537a52e9fb7b501016'
         '8bf9522c22bf5347d0238b287c076d9c'
         '62de608ae17b5f48404faf024d315166'
         'de5f78b6d2f7e49cae8cda279b11cf91'
         'd861e15ff97db75386b2249afa57c83e')
sha1sums=('a4b552d203678933c2ab7402f350835f3651faed'
          '726877a33b340a7d03e2601a50e13527d9766946'
          'c8441f9e9111aaeca1220ff5646cbe3560381670'
          'b42b3f80aa3bf9865ca1fc791adf6654e20408f4'
          '65ca422e5ed157296ac5feaef8ad909dd6948e1c')
sha224sums=('16a906fee80d2f928008b4e0c612e619b1a2e4faff2a1a0ffd16eeff'
            '84d80befc7e9f6e2dd6182ce82ed4cb39ad89bf1f663e44ab9ca0f6b'
            '87e9a0b59e133e3d2978143506bef965c2db2a60a65bc7d078145e32'
            '5cf09e93f6eb06d55ecb8c9c0e7a039833ccdce964793261ff28d685'
            'e7eff1e5cc154dc6c4be799d7f1fb52cca3b0eb4433c203bbce4bc31')
sha256sums=('b64598979e289d9ee1b08b6b4f71fd61f4cf038a3fa0f966e97fbbbdabaeed75'
            'de4d18a0a9ff266621ae25df3e768129a78c9fcdccd661905bff45b1f68c45c2'
            '7561e839a86a6ca1e10a06d6af78d56424fe870bdc1e066e5c5f78e3f50ed345'
            '0c7785739db04525d2bf84e8bdf82e23791d8489985a066232c4763c4b764bd1'
            'fcfe26239459e9022ab3c5fe509d6dfcdc551b27031cb947eb964d56f5f52a21')
sha384sums=('068c0c0cc5315f138318e562e285fc6435fb023aec6400f3ad1eb22a4a66e21d0159697cd74941103559a7b1dbbbb12e'
            '319b723a30b26e16d092b52ddce0acbc9e9e7446b7ae0a44105ab02715c6d0a60b52c1c311161cf7edf908dbc1fe94a1'
            '934d1c3e5f57b4488d93146af24cc81e39384b5d200ed96d249b67999b818490b58da45c4dfe67a3c4e6ca860909ff49'
            '0ff64290a4fca814b777ac62579ee71b6ca5ad6aa64d2219b1a07585e23a4f5781929f46fd7db5714b259104b691e62a'
            '8f082f559827ad42beecfa9e437413dad5fb27db942cba213c4ae08ae9136d0b42d5bb624d58a8388cc6f1b2d717dfbc')
sha512sums=('b3fc962cc952bf3a2ea88a1545eb8b259912c3191f8462115fa62ec8c24bfc5aa69b54428da428dfa61c38a1f7012bf414ae9a7ca12f216e97b3c79eb752cc44'
            '5f46abf8f5dc6981d917e25ade7bbf4c56f9961c191c31c4b7be004ad7ae7f2cc825ec85731fea33fd39ce3c811fcb5a7e6f76f79f158bad77d99009e9ef029a'
            'e769cc81eb51ea2a76496bc4aacbf7a10f0fccc04f9bc87126db83f77b4d00b8a1c46f197fd36890294d781919d8077b75919d31ebbd4ba817d7e783f5fa16f7'
            '75ee20b43c3dbecc723c1929204cbeab859e5feac77e92851f60938762cf8b5bb6212076efccf0d144f5ee84655c679cff3f71a6a39181023f288ba0a29e21b4'
            'e2370fa550009d24e355bf434efa66d41583881bcd0890c5f226b2c01587762405780b7b4fa4cf45a7422beb6e358036696cb0c0ecc02011c7f9c80c7ca8f950')
b2sums=('aa85dcb52df80aeed19b5dcd5f3bf417f237afeb9593bc0cef8b6efc84cb2b8927c5b00041b87db8815630fb20ef507d767c0c4234ab5ae57aa14a978eca25d0'
        '2cff7210a570707ae9d201630855e2d7bc3e3300f82d3ae9dd90f602ef56d7bb3c0426bf3b502375d278cdd0a7127d2171bec3edfae078a992febddf810fc9ba'
        '65061ad399169bf8b53c7ae00225a2160831b46fa792bf97e08c990f461e4326aa3365d7c1924b1337edf18d0702c4543dbf4520b7ce0f254e4f729324d390b7'
        '0c4be23aa690e866c8673a0aaf09bc32139c4523a393f36a2ee8a89332ca3bf1611bc57cd7e7be04dbc874017bf9b5ab10ab43a69e183b2586cf631f78f37772'
        'e196a0189e3859346ff20d099e2ca0d6d358e8bbc424027e8f6e33ea4e469e3ea6249a1eea3d29ee90bc412b038f339c9b43ff7e9f7bafffcaa78fe0f96b2779')
b3sums=('cd0e5d8de2d0357dda7b1995abd8a991f40747d303116d28c75c04365aea4308'
        '8250ef668dd5a964de1cb706a109d4bf4310f2f615a22c8cbde3f25e1b32aa10'
        '43d4776a314eb616f9129befc93ce8754b30989946875659e7a1b5b1cd479e89'
        '760342cc68558686709daec997ce978faf96467f95fa1dd176ba2bad3a40bfb8'
        'ba8ca2ede795b983a5360e350aff4cde00e91217f4a2ffcb60679643cc096c3e')

prepare() {
    # Helper files live beside the PKGBUILD; put them in the extracted tree so
    # release.sh can be run from either the build dir or the installed tree.
    install -m755 "$srcdir/release.sh" "$srcdir/$_srcname/tools/release.sh"
    install -m644 "$srcdir/release_manifest.c" "$srcdir/$_srcname/tools/release_manifest.c"
    install -m644 "$srcdir/release_archives.rs" "$srcdir/$_srcname/tools/release_archives.rs"
    install -m755 "$srcdir/release.sh" "$srcdir/$_srcname/release.sh"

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
