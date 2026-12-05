/* generate a minimal cube .3ds (public domain test fixture) */
#include <stdio.h>
#include <string.h>

static FILE *f;
static void w8(unsigned v) { fputc((int)(v & 0xff), f); }
static void w16(unsigned v) { w8(v); w8(v >> 8); }
static void w32(unsigned long v) { w16((unsigned)v); w16((unsigned)(v >> 16)); }
static void wf(float x) { unsigned char b[4]; memcpy(b, &x, 4); fwrite(b, 1, 4, f); }

/* unit cube, 8 verts */
static const float verts[8][3] = {
  {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
  {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}
};
/* 12 triangles */
static const unsigned faces[12][3] = {
  {0,1,2},{0,2,3},{5,4,7},{5,7,6},{4,0,3},{4,3,7},
  {1,5,6},{1,6,2},{4,5,1},{4,1,0},{3,2,6},{3,6,7}
};

int main(int argc, char **argv) {
  int i, j;
  if (argc < 2) { fprintf(stderr, "usage: %s out.3ds\n", argv[0]); return 1; }
  f = fopen(argv[1], "wb");
  if (!f) { perror(argv[1]); return 1; }

  /* lengths include the 6-byte chunk header and all subchunks */
  w16(0x4D4D); w32(237);          /* MAIN */
  w16(0x3D3D); w32(231);          /*  EDIT */
  w16(0x4000); w32(225);          /*   OBJBLOCK */
  fwrite("cube", 1, 5, f);        /*   ASCIIZ name "cube\0" */
  w16(0x4100); w32(214);          /*    TRIMESH */
  w16(0x4110); w32(104);          /*     VERTLIST */
  w16(8);
  for (i = 0; i < 8; i++) for (j = 0; j < 3; j++) wf(verts[i][j]);
  w16(0x4120); w32(104);          /*     FACELIST */
  w16(12);
  for (i = 0; i < 12; i++) {
    w16(faces[i][0]); w16(faces[i][1]); w16(faces[i][2]); w16(0);
  }
  fclose(f);
  return 0;
}
