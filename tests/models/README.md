# Test model fixtures

Small assets used by the loader test (`tests/loaders.c`). Every file here is
in the **public domain**. They were authored or generated for this test suite,
contain no third-party content, and carry no attribution requirement.

| File | Format | Contents |
|------|--------|----------|
| `cube.jaw` | Jaw3D | unit cube, 8 vertices, 12 triangles |
| `cube.obj` | Wavefront OBJ | unit cube, 8 vertices, 6 quads (12 triangles) |
| `cube.cob` | ASCII Caligari COB | unit cube, 8 vertices, 12 triangles |
| `cube.3ds` | 3D Studio | unit cube, 8 vertices, 12 triangles |
| `cube.pcx` | ZSoft PCX, 8bpp | 16x16 image, 16 distinct palette colors |

The geometry fixtures are the same unit cube spanning -1..1 on each axis, so a
loader is expected to report 8 vertices and 12 triangles for each one.

## Regenerating the binary fixtures

The text fixtures are edited by hand. The two binary fixtures are produced by
the small generators kept alongside them, so their provenance is fully
reproducible:

    cc -O2 mk3ds.c -o mk3ds && ./mk3ds cube.3ds
    cc -O2 mkpcx.c -o mkpcx && ./mkpcx cube.pcx

The generators write little-endian files, matching the on-disk byte order of
both formats. The readers decode them byte by byte, so the committed fixtures
load identically on little-endian and big-endian hosts. The generators are not
part of the library build.
