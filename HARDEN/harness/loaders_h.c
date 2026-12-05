/* loaders_h.c : HARDEN falsifier harness for the plush asset loaders.

   Each mode crafts a hostile input file in the scratch path and calls the
   matching reader, compiled from the real source under ASan+UBSan. On the
   unfixed code a mode reproduces its finding (a sanitizer report or a crash);
   once the finding is fixed the reader rejects the input and the mode prints
   "survived". Build line and expected output are in README.md.

   Usage: loaders_h <mode> <tmpdir>
   modes: 3ds-faceidx 3ds-recurse cob-faceidx cob-poly jaw-faceidx pcx-dim */

#include "plush.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- little byte buffer + 3DS chunk builder (host little-endian) ---- */

static unsigned char buf[1 << 22];
static size_t blen;

static void u8(unsigned v)  { buf[blen++] = (unsigned char) v; }
static void u16(unsigned v) { u8(v & 0xff); u8((v >> 8) & 0xff); }
static void u32(unsigned v) { u16(v & 0xffff); u16((v >> 16) & 0xffff); }
static void f32(float x)    { unsigned char *p = (unsigned char *) &x; int i;
                              for (i = 0; i < 4; i++) u8(p[i]); }
static void az(const char *s) { do u8((unsigned char) *s); while (*s++); }

/* 3DS chunk = [id:2][len:4][payload]; len covers the whole chunk. */
static size_t cbeg(unsigned id) { u16(id); size_t at = blen; u32(0); return at; }
static void cend(size_t at) {
  unsigned len = (unsigned) (blen - (at - 2));
  buf[at] = len & 0xff; buf[at + 1] = (len >> 8) & 0xff;
  buf[at + 2] = (len >> 16) & 0xff; buf[at + 3] = (len >> 24) & 0xff;
}

static char path[4096];

static const char *writefile(const char *dir, const char *name) {
  FILE *f;
  snprintf(path, sizeof(path), "%s/%s", dir, name);
  f = fopen(path, "wb");
  if (!f) { perror(path); exit(2); }
  if (blen && fwrite(buf, 1, blen, f) != blen) { perror("fwrite"); exit(2); }
  fclose(f);
  return path;
}

static void writetext(const char *dir, const char *name, const char *text) {
  FILE *f;
  snprintf(path, sizeof(path), "%s/%s", dir, name);
  f = fopen(path, "wb");
  if (!f) { perror(path); exit(2); }
  fputs(text, f);
  fclose(f);
}

/* ---- modes ---- */

/* H-001: a trimesh face references vertex 5000 with only 1 vertex present. */
static int m_3ds_faceidx(const char *dir) {
  size_t main_, mesh, objb, tri, vl, fl;
  pl_Obj *o;
  blen = 0;
  main_ = cbeg(0x4D4D);
    mesh = cbeg(0x3D3D);
      objb = cbeg(0x4000); az("o");
        tri = cbeg(0x4100);
          vl = cbeg(0x4110); u16(1); f32(0); f32(0); f32(0); cend(vl);
          fl = cbeg(0x4120); u16(1); u16(5000); u16(1); u16(2); u16(0); cend(fl);
        cend(tri);
      cend(objb);
    cend(mesh);
  cend(main_);
  o = plRead3DSObj((char *) writefile(dir, "evil.3ds"), NULL);
  if (o) plObjDelete(o);
  printf("survived\n");
  return 0;
}

/* H-002: deeply nested container chunks drive unbounded recursion. */
static int m_3ds_recurse(const char *dir) {
  pl_Obj *o;
  unsigned n = 300000, k;
  blen = 0;
  /* n nested 0x3D3D (func NULL -> recurse) chunks, outer first. */
  for (k = 0; k < n; k++) { u16(0x3D3D); u32(6 * (n - k)); }
  o = plRead3DSObj((char *) writefile(dir, "deep.3ds"), NULL);
  if (o) plObjDelete(o);
  printf("survived\n");
  return 0;
}

/* H-004: a COB triangle names vertex index 9999 with one vertex present. */
static int m_cob_faceidx(const char *dir) {
  pl_Obj *o;
  writetext(dir, "evil.cob",
    "Caligari\n"
    "Transform\n"
    "1 0 0 0\n0 1 0 0\n0 0 1 0\n0 0 0 1\n"
    "World Vertices 1\n"
    "0 0 0\n"
    "Texture Vertices 1\n"
    "0 0\n"
    "Faces 1\n"
    "Face verts 3\n"
    "<9999,0> <0,0> <0,0>\n");
  o = plReadCOBObj(path, NULL);
  if (o) plObjDelete(o);
  printf("survived\n");
  return 0;
}

/* H-005: a COB face declares 20 vertices; p[16]/m[16] are read past the end. */
static int m_cob_poly(const char *dir) {
  pl_Obj *o;
  writetext(dir, "poly.cob",
    "Caligari\n"
    "Transform\n"
    "1 0 0 0\n0 1 0 0\n0 0 1 0\n0 0 0 1\n"
    "World Vertices 1\n"
    "0 0 0\n"
    "Texture Vertices 1\n"
    "0 0\n"
    "Faces 1\n"
    "Face verts 20\n"
    "<0,0> <0,0> <0,0> <0,0> <0,0> <0,0> <0,0> <0,0> "
    "<0,0> <0,0> <0,0> <0,0> <0,0> <0,0> <0,0> <0,0> "
    "<0,0> <0,0> <0,0> <0,0>\n");
  o = plReadCOBObj(path, NULL);
  if (o) plObjDelete(o);
  printf("survived\n");
  return 0;
}

/* H-007: a JAW triangle names vertex 9999 with one vertex present. */
static int m_jaw_faceidx(const char *dir) {
  pl_Obj *o;
  writetext(dir, "evil.jaw",
    "Light: (0,0,0)\n"
    "0: 0 0 0\n"
    "tri 9999, 1, 2\n");
  o = plReadJAWObj(path, NULL);
  if (o) plObjDelete(o);
  printf("survived\n");
  return 0;
}

/* H-008: a PCX whose right edge is left of its left edge gives width 0, so the
   decode writes <height> bytes into a zero-size allocation. */
static int m_pcx_dim(const char *dir) {
  pl_Texture *t;
  int i;
  blen = 0;
  u8(10);        /* manufacturer */
  u8(5);         /* version   == 5 */
  u8(1);         /* encoding  == 1 */
  u8(8);         /* bpp       == 8 */
  u16(1);        /* sx = 1 */
  u16(0);        /* sy = 0 */
  u16(0);        /* ex = 0  -> width  = 0 - 1 + 1 = 0 */
  u16(9);        /* ey = 9  -> height = 9 - 0 + 1 = 10 */
  while (blen < 128) u8(0);     /* rest of the 128-byte header */
  for (i = 0; i < 64; i++) u8(i & 63);  /* literal pixel bytes (< 192) */
  for (i = 0; i < 768 + 1; i++) u8(0);  /* room for a trailing palette */
  t = plReadPCXTex((char *) writefile(dir, "evil.pcx"), 0, 0);
  if (t) { free(t->Data); free(t->PaletteData); free(t); }
  printf("survived\n");
  return 0;
}

int main(int argc, char **argv) {
  const char *mode, *dir;
  if (argc < 3) { fprintf(stderr, "usage: %s <mode> <tmpdir>\n", argv[0]); return 2; }
  mode = argv[1];
  dir = argv[2];
  if (!strcmp(mode, "3ds-faceidx")) return m_3ds_faceidx(dir);
  if (!strcmp(mode, "3ds-recurse")) return m_3ds_recurse(dir);
  if (!strcmp(mode, "cob-faceidx")) return m_cob_faceidx(dir);
  if (!strcmp(mode, "cob-poly"))    return m_cob_poly(dir);
  if (!strcmp(mode, "jaw-faceidx")) return m_jaw_faceidx(dir);
  if (!strcmp(mode, "pcx-dim"))     return m_pcx_dim(dir);
  fprintf(stderr, "unknown mode: %s\n", mode);
  return 2;
}
