# astiautils

Shared userspace helpers for the Astia command-line tools:
`libastiautils.so`.

The library holds what `utils/coreutils/src/common.h` and
`utils/sysutils/src/common.h` used to duplicate as `static` functions in
every utility: buffered I/O, the line reader, argument walking and GNU-style
option permutation, and the help/usage/version rendering with the option
table. Utilities keep their own program logic; only the shared plumbing lives
here.

## Layout

- `include/astia/utils/` - public headers, installed under
  `lib/include/astia/utils/` in an Astia sysroot.
- `src/` - implementation.
- `tests/` - host tests (`run.sh`) and the in-guest consumer (`smoke.c`).

## ABI

The library has the soname `libastiautils.so.1`. Public entry points are
exported with default visibility; everything else is hidden. The structs
`cu_line_reader`, `cu_args`, `cu_option` and `cu_stack` are stack-allocated by
callers and are therefore part of the ABI - changing their layout requires a
soname major bump.

## Building

Against an Astia sysroot produced by the Astia build:

```sh
ASTIA_SYSROOT=/path/to/sysroot ./build.sh
```

The output is `build/lib/libastiautils.so.1.0.0` with the `.so.1` and `.so`
symlinks. `ASTIA_ARCH=aarch64` selects the second architecture and `CLANG`
the compiler.

## Testing

```sh
sh tests/run.sh
```

runs the host tests. `tests/smoke.c` is a tiny consumer that is linked
against the cross-built shared object and run under QEMU on the real kernel.
