# Plush 3D v1.2.0

Plush is a small, portable 3D rendering library written in C. It renders
shaded, textured, and environment-mapped triangle meshes into an 8-bit
(palettized) framebuffer in software, with no external dependencies beyond the
C standard library and the math library.

[![CI](https://github.com/OrangeTide/plush/actions/workflows/ci.yml/badge.svg)](https://github.com/OrangeTide/plush/actions/workflows/ci.yml)

<p align="center">
  <img src="docs/img/sphere.png" width="32%" alt="Gouraud-shaded sphere">
  <img src="docs/img/torus.png" width="32%" alt="Gouraud-shaded torus">
  <img src="docs/img/textured.png" width="32%" alt="Perspective-textured cube">
</p>

<p align="center"><em>Rendered by the library into an 8-bit framebuffer.
Regenerate with <code>docs/screenshots.c</code>.</em></p>

## Features

- Software rasterization to an 8bpp framebuffer, with a Z-buffer or the
  painter's algorithm.
- Fill modes: solid, environment mapped, textured, perspective textured,
  perspective environment, texture + environment, and translucent.
- Texture and environment combining modes (add, multiply, average, subtract,
  min, max).
- Light shading: none, flat, Gouraud, and distance based.
- Any number of cameras, with pitch, pan, and roll control and target
  tracking.
- Any number of point and directional lights, each with its own intensity;
  point lights have distance falloff.
- Hierarchical objects with mesh readers for 3DS, Caligari COB, Jaw3D, and
  Wavefront OBJ.
- PCX texture reader with palette optimization and automatic rescaling.
- Primitive builders (box, sphere, cylinder, cone, torus).
- Spline interpolation with tension, continuity, and bias control.
- A 4x4 matrix manipulation library.
- A small, easy to use, cross-platform API, and an architecture that makes it
  simple to add new rasterizers.

## Building

Two makefiles are provided.

### Portable build (POSIX make)

`Makefile` is written for POSIX make and also works unmodified with GNU make
and BSD make. It builds the static library `libplush.a`.

    make            build libplush.a (default)
    make test       build and run the test suite
    make install    install the library and public headers under PREFIX
    make uninstall  remove the installed files
    make clean      remove build products

Override variables on the command line as needed:

    make CC=clang CFLAGS="-O2 -g"
    make PREFIX=/usr/local install
    make DESTDIR=/tmp/stage install

`install` copies `libplush.a` to `$(PREFIX)/lib` and the public headers
(`plush.h`, `pl_conf.h`, `pl_defs.h`, `pl_types.h`) to `$(PREFIX)/include`.
`PREFIX` defaults to `/usr/local`, and `DESTDIR` prepends a staging directory.

### DOS/32 build (Open Watcom)

`Makefile.wat` is an Open Watcom makefile for a 32-bit protected-mode DOS
build. Build it with `wmake` and the Open Watcom tools (`wcc386`, `wlib`,
`wlink`):

    wmake -f Makefile.wat         build plush.lib (default)
    wmake -f Makefile.wat test    build and run the smoke test
    wmake -f Makefile.wat clean   remove build products

It links the test against the DOS/4G extender. It builds on a DOS host and
when cross building from another host, for example an Open Watcom install on
Linux. Running the test needs a DOS environment with `dos4gw.exe` reachable,
so on a cross host run `tests/smoke.exe` under a DOS emulator. The 16-bit DOS
model will not build, because one array in `render.c` is larger than 64 KB and
only fits the flat 386 model.

You can also add all of the `.c` files to a project of your own. The integer
types in `pl_conf.h` size themselves from `<stdint.h>`, so no manual edits are
needed for a new platform. `pl_conf.h` and `pl_defs.h` still hold a few feature
defines you may want to review.

## Testing

`make test` builds and runs the suite:

- `tests/smoke.c` renders a scene headless and checks the drawn pixel count.
- `tests/readers.c` loads a 3DS model and PCX texture, checks the parsed
  geometry, and renders a frame.
- `tests/loaders.c` loads a unit cube in every geometry format plus a PCX and
  renders each.
- `tests/golden.c` hashes the whole framebuffer for a fixed set of scenes and
  compares against compiled-in golden values, catching any change to the
  rendered image bit for bit.

The fixtures under `tests/models/` are public domain. See
`tests/models/README.md`.

## Portability

This source release has been modernized for current toolchains. It builds
warning-free under `-Wall -Wextra` and its test suite passes on:

| Target | Notes |
|--------|-------|
| Linux x86-64, Linux aarch64, macOS arm64 | gcc and clang, 64-bit LP64 |
| Linux x86-32 | 32-bit ILP32 |
| Linux m68k, big-endian | under QEMU user-mode emulation |
| DOS/32 protected mode | Open Watcom wcc386 |

These targets run in continuous integration. The byte order neutral readers
and the framebuffer golden hashes are verified identical on little-endian and
big-endian hosts. See [PORTING.md](PORTING.md) for the assumptions the code
relies on, including the one case (perspective-correct texturing under x87)
that is not bit-reproducible across every target.

## Repository layout

    *.c, *.h            the library sources and public headers
    Makefile            portable build (POSIX make)
    Makefile.wat        DOS/32 build (Open Watcom)
    tests/              smoke, reader, loader, and golden tests
    tests/models/       public-domain asset fixtures and their generators
    docs/               screenshot generator and rendered images
    examples/           original example programs and assets
    PORTING.md          portability assumptions and notes
    LICENSE.TXT         license

The library sources are `cam.c`, `clip.c`, `light.c`, `make.c`, `mat.c`,
`math.c`, `obj.c`, the rasterizers `pf_ptex.c`, `pf_solid.c`, `pf_tex.c`,
`pf_trans.c`, `plush.c`, the readers `read_3ds.c`, `read_cob.c`, `read_jaw.c`,
`read_obj.c`, `read_pcx.c`, `render.c`, `spline.c`, and `text.c`.

## Notes

On some platforms, such as DOS, your startup code must disable floating point
exceptions for parts of Plush (for example perspective correction) to work
correctly:

```c
#include <float.h>
_control87(MCW_EM, MCW_EM);
```

## History

Plush was written by Justin Frankel and released by Nullsoft between 1996 and
2000. This repository is the 1.2.0 release, modernized for current toolchains:
the autotools build was replaced with the portable makefiles above, the
integer types were moved to `<stdint.h>` for correct behavior on 64-bit and
other data models, undefined behavior found by sanitizers was fixed, a
Wavefront OBJ reader was added, and a cross-architecture test suite and CI were
added. There is additional API documentation in the comments of `plush.h` and
the `pl_*.h` headers.

## License

    Copyright (C) 1996-1998, Justin Frankel
    Copyright (C) 1998-2000, Nullsoft, Inc.

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
       claim that you wrote the original software. If you use this software
       in a product, an acknowledgment in the product documentation would be
       appreciated but is not required.
    2. Altered source versions must be plainly marked as such, and must not be
       misrepresented as being the original software.
    3. This notice may not be removed or altered from any source distribution.

    Justin Frankel
    justin@nullsoft.com
