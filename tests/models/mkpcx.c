/* generate a minimal 16x16 8bpp ZSoft v5 PCX (public domain test fixture) */
#include <stdio.h>

#define W 16
#define H 16

static FILE *f;
static void w8(unsigned v) { fputc((int)(v & 0xff), f); }
static void w16(unsigned v) { w8(v); w8(v >> 8); }

int main(int argc, char **argv) {
  int x, y, i;
  if (argc < 2) { fprintf(stderr, "usage: %s out.pcx\n", argv[0]); return 1; }
  f = fopen(argv[1], "wb");
  if (!f) { perror(argv[1]); return 1; }

  /* 128-byte header */
  w8(0x0A);            /* manufacturer */
  w8(5);               /* version 5 */
  w8(1);               /* RLE encoding */
  w8(8);               /* 8 bits per pixel */
  w16(0); w16(0);      /* xmin, ymin */
  w16(W - 1); w16(H - 1); /* xmax, ymax */
  w16(72); w16(72);    /* hdpi, vdpi */
  for (i = 0; i < 48; i++) w8(0); /* 16-color egapalette (unused) */
  w8(0);               /* reserved */
  w8(1);               /* color planes */
  w16(W);              /* bytes per line */
  w16(1);              /* palette info */
  w16(0); w16(0);      /* hscreen, vscreen */
  for (i = 0; i < 54; i++) w8(0); /* filler to 128 bytes */

  /* image data, one row at a time. Pixel values stay below 0xC0 so each
     byte is a plain literal, never mistaken for an RLE run marker. */
  for (y = 0; y < H; y++)
    for (x = 0; x < W; x++)
      w8((unsigned)((x ^ y) & 0x0f)); /* values 0..15 */

  /* 256-color palette trailer: 0x0C marker then 768 RGB bytes */
  w8(0x0C);
  for (i = 0; i < 256; i++) {
    if (i < 16) { w8(i * 16); w8(i * 8); w8(255 - i * 16); } /* 16 distinct */
    else { w8(0); w8(0); w8(0); }
  }
  fclose(f);
  return 0;
}
