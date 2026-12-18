#!/bin/sh
# Build libastiautils.so against an Astia sysroot.
#
#   ASTIA_SYSROOT=/path/to/sysroot ./build.sh
#
# The headers under include/ are the public interface; everything else is
# private to the library.  ASTIA_ARCH selects the target (x86_64 or aarch64)
# and CLANG the compiler, exactly like the other Astia component builds.
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
sysroot=${ASTIA_SYSROOT:-/tmp/astia-zsh-build/sysroot}
clang=${CLANG:-clang}
arch=${ASTIA_ARCH:-x86_64}

case "$arch" in
    x86_64)
        target=${ASTIA_TARGET:-x86_64-unknown-elf}
        arch_flags=-mno-red-zone
        ;;
    aarch64)
        target=${ASTIA_TARGET:-aarch64-unknown-elf}
        arch_flags="-mno-outline-atomics -mstrict-align"
        ;;
    ppc64)
        target=${ASTIA_TARGET:-powerpc64-unknown-linux-gnu}
        arch_flags="-mcpu=power8 -mabi=elfv2 -mbig-endian -fuse-ld=lld -no-pie"
        ;;
    mips64)
        target=${ASTIA_TARGET:-mips64-linux-gnuabi64}
        arch_flags=${ASTIA_ARCH_CFLAGS:--march=mips64r2 -mabi=64 -mbig-endian -msoft-float -fuse-ld=lld}
        ;;
    *)
        echo "astiautils: unknown ASTIA_ARCH '$arch'" >&2
        exit 1
        ;;
esac

if [ ! -f "$sysroot/lib/libc.so" ]; then
    echo "Astia sysroot missing: $sysroot/lib/libc.so" >&2
    exit 1
fi

resource_dir=$($clang --target=$target -print-resource-dir)
out=${ASTIAUTILS_BUILD:-$root/build}

mkdir -p "$out/obj" "$out/lib"

for source in "$root"/src/*.c; do
    name=$(basename "$source" .c)

    # shellcheck disable=SC2086
    $clang --target=$target -ffreestanding -fno-builtin -fPIC -ftls-model=initial-exec \
        -fno-stack-protector -fno-asynchronous-unwind-tables $arch_flags \
        -fvisibility=hidden \
        -nostdinc -isystem "$resource_dir/include" \
        -isystem "$sysroot/lib/include" -isystem "$sysroot/include" \
        -I "$root/include" \
        -c "$source" -o "$out/obj/$name.o"
done

# shellcheck disable=SC2086
$clang --target=$target -fPIC $arch_flags -no-pie -nostdlib -Wl,-shared -Wl,-Bdynamic \
    -Wl,-soname,libastiautils.so.1 \
    -Wl,-rpath-link,"$sysroot/lib" \
    -o "$out/lib/libastiautils.so.1.0.0" "$out"/obj/*.o "$sysroot/lib/libc.so"

ln -sfn libastiautils.so.1.0.0 "$out/lib/libastiautils.so.1"
ln -sfn libastiautils.so.1 "$out/lib/libastiautils.so"

printf 'built Astia astiautils: %s\n' "$out/lib/libastiautils.so.1.0.0"

# Pin the mips64 target shape so a wrong target or flag set cannot pass
# silently: ELF64, big-endian, MIPS, a shared object, and no text relocations.
if [ "$arch" = mips64 ] && command -v readelf >/dev/null 2>&1; then
    object=$out/lib/libastiautils.so.1.0.0
    header=$(readelf -h "$object")

    case $header in *"ELF64"*) ;; *) echo "astiautils: $object is not ELF64" >&2; exit 1 ;; esac
    case $header in *"big endian"*) ;; *) echo "astiautils: $object is not big-endian" >&2; exit 1 ;; esac
    case $header in *"MIPS"*) ;; *) echo "astiautils: $object is not MIPS" >&2; exit 1 ;; esac
    case $header in *"DYN"*) ;; *) echo "astiautils: $object is not a shared object" >&2; exit 1 ;; esac

    if readelf -d "$object" | grep -q TEXTREL; then
        echo "astiautils: $object has text relocations" >&2
        exit 1
    fi

    # The FP ABI follows the effective flags, not a fixed expectation.
    case $arch_flags in
        *-msoft-float*) expected_abi="Soft float" ;;
        *) expected_abi="Hard float" ;;
    esac

    if ! readelf -A "$object" | grep -q "FP ABI: $expected_abi"; then
        echo "astiautils: $object FP ABI does not match '$expected_abi'" >&2
        exit 1
    fi
fi
