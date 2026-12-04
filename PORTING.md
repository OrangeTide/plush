# Porting Plush

This file records the assumptions the Plush source relies on, so that a port
to a new platform can be judged against a short checklist rather than by
reading every file.

## Targets exercised in CI

The build is warning-free under `-O2 -Wall -Wextra` (gcc and clang) and the
test suite passes on:

- Linux x86-64, Linux aarch64, macOS arm64. 64-bit, LP64 data model.
- Linux x86-32. 32-bit, ILP32 data model.
- Linux m68k, big-endian, run under QEMU user-mode emulation.
- DOS/32 protected mode, built with Open Watcom `wcc386`.

Between them these cover both common data models (ILP32 and LP64), both byte
orders, and both signednesses of `char`.

## Assumptions the code relies on

A target that satisfies all of the following should work:

1. **Two's-complement signed integers.** Required by C23 and true on every
   target Plush has ever run on.

2. **8-bit bytes (`CHAR_BIT == 8`).** The binary readers assemble multi-byte
   values one byte at a time and assume each byte carries 8 bits. The 8bpp
   rasterizer also assumes a byte per pixel.

3. **Exact-width integer types exist.** `pl_conf.h` includes `<stdint.h>` and
   defines `pl_sInt32`/`pl_uInt32` and `pl_sInt16`/`pl_uInt16` from the
   `int32_t`/`int16_t` family. This is the fix that made the library correct on
   LP64: the fixed-width fields that formerly used `long` are now 32 bits on
   every data model. `pl_sInt`/`pl_uInt` remain plain `int`/`unsigned` and are
   used only where a natural-width integer is wanted.

4. **IEEE-754 single-precision `float`, 32 bits.** `pl_Float`, `pl_ZBuffer`,
   and `pl_IEEEFloat32` are all `float`. The binary 3DS reader reads stored
   IEEE 32-bit bit patterns. See the endianness note below for why this is
   still byte-order neutral, and the "single IEEE-dependent spot" section for
   the one place that would need attention on a non-IEEE FPU.

5. **`char` may be signed or unsigned.** Code that reads bytes with `fgetc`
   stores the result in an `int` and compares against `EOF` before narrowing,
   so an unsigned `char` (as on ARM and m68k) does not break end-of-file
   detection.

6. **`uintptr_t` round-trips a pointer.** The 3DS reader temporarily parks
   small vertex indices in pointer-typed fields during a two-pass load. Those
   conversions go through `uintptr_t`, so they are correct on LP64 where a
   pointer is wider than `int`.

## Byte order

The code is endian-neutral and is meant to stay that way, so that targets such
as classic m68k, ColdFire, or PalmOS remain reachable.

- The binary file formats (3DS, PCX) are little-endian on disk. The readers
  never cast a multi-byte buffer to an integer. They read individual bytes and
  combine them with shifts, for example `r = fgetc(f); r |= fgetc(f) << 8;`.
  That arithmetic produces the same value regardless of host byte order.

- Float values in 3DS are read by assembling the 32-bit IEEE bit pattern the
  same byte-at-a-time way into a `uint32_t`, then copying those bits into a
  `float` with `memcpy`. The `memcpy` avoids a strict-aliasing violation and
  does not reinterpret anything across endianness, because the integer and the
  float are stored with the same byte order on the host. This was confirmed
  empirically: the big-endian m68k reader test produces the same vertex data
  and the same rendered pixel count as the little-endian x86-64 run.

- COB and JAW are text formats. Their numbers are parsed with `sscanf`, so they
  carry no byte-order dependency at all.

## The single IEEE-dependent spot

Only the binary 3DS reader depends on the host `float` being IEEE-754 with the
same byte order as its integers. That dependency lives in
`_pl3DSReadFloat` and `_pl3DSReadDWord` in `read_3ds.c`. A host with a
non-IEEE floating-point format, or one that stored `float` and `int` in
opposite byte orders, would need those two functions adjusted. Nothing else in
the library inspects the bit layout of a float, and the COB, JAW, and PCX
readers are unaffected.

## 16-bit and segmented targets

The 32-bit flat and 64-bit builds are the supported configurations. A 16-bit
segmented model (real-mode DOS, for example) does not build, because
`render.c` holds a static array of face records that exceeds 64 KB and so
cannot live in a single 16-bit segment. The Open Watcom makefile therefore
targets the 32-bit flat DOS/4G model, not 16-bit DOS.

## Verifying a new port

Build and run the test suite:

    make test

`tests/smoke.c` renders a scene headless and checks the drawn pixel count.
`tests/readers.c` loads the bundled 3DS model and PCX texture, checks the
parsed geometry, confirms the decoded vertex coordinates are finite and in a
sane range (which catches a byte-order mistake in float decoding), then frames
a camera on the model and renders it. Matching pixel counts across a
little-endian and a big-endian run are good evidence that a port is clean.

To cross-build and run under an emulator, point the toolchain variables at the
cross tools and set `RUNNER` to the emulator, for example:

    make CC=m68k-linux-gnu-gcc AR=m68k-linux-gnu-ar RANLIB=m68k-linux-gnu-ranlib \
         CFLAGS="-O2 -static" LDFLAGS="-static" RUNNER=qemu-m68k test
