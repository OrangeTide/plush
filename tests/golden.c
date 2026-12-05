/* golden.c: architecture-independent render regression test.

   Renders a fixed set of scenes into an 8bpp framebuffer and compares a hash
   of the whole framebuffer against a compiled-in golden value. A mismatch
   means the rendered image changed, bit for bit.

   The scenes are built to be independent of the host math library so the same
   golden holds on every architecture. The box geometry is explicit (no
   sin/cos), it is posed with a precomputed rotation matrix instead of a
   runtime rotation (GenMatrix is cleared), and the camera has no rotation. The
   only library-math left in the path is sqrt (correctly rounded everywhere)
   and a single tan() for the field of view, whose effect is a sub-pixel global
   scale. The framebuffer hashes have been verified identical on x86-64,
   x86-32 (x87), and big-endian m68k.

   Perspective-correct texturing (PerspectiveCorrect > 0) is deliberately not
   covered here. Its per-pixel 1/z division is evaluated in 80-bit extended
   precision on x87 (the default for plain -m32) and in single precision
   everywhere else, so the quantized result differs between x87 and
   SSE/ARM/m68k. The flat, Gouraud, affine-texture, and texture+environment
   paths do no such per-pixel division and are bit-identical across all of
   them. The env-max scene also guards the texture-environment palette builder
   (mat.c _plGenerateTextureEnvPalette). See PORTING.md.

   Exits 0 if every scene matches its golden, 1 otherwise.
*/

#include <stdio.h>
#include <string.h>

#include <plush.h>

#define SW 160
#define SH 120

/* Precomputed pose: plMatrixRotate(X,25) * plMatrixRotate(Y,40). Baked in so
   no sin/cos runs at render time. */
static const pl_Float POSE[16] = {
  0.766044438f, 0.271653801f, -0.58256346f, 0.0f,
  0.0f, 0.906307817f, 0.42261827f, 0.0f,
  0.642787635f, -0.323744386f, 0.694272041f, 0.0f,
  0.0f, 0.0f, 0.0f, 1.0f,
};

static pl_uChar fb[SW * SH];
static pl_uChar palette[768];

static unsigned long long fnv1a(const unsigned char *p, long n) {
  unsigned long long h = 1469598103934665603ULL;
  long i;
  for (i = 0; i < n; i++) {
    h ^= (unsigned long long) p[i];
    h *= 1099511628211ULL;
  }
  return h;
}

/* Render one posed box with the given material, return the framebuffer hash
   and the number of non-zero pixels. */
static unsigned long long render_box(pl_Mat *m, long *drawn) {
  pl_Obj *box;
  pl_Cam *cam;
  pl_Light *light;
  long d = 0;
  int px;

  box = plMakeBox(2.0, 2.0, 2.0, m);
  box->GenMatrix = 0;
  memcpy(box->Matrix, POSE, sizeof(POSE));
  memcpy(box->RotMatrix, POSE, sizeof(POSE));

  cam = plCamCreate(SW, SH, SW * 3.0 / (SH * 4.0), 90.0, fb, NULL);
  cam->X = 0.0;
  cam->Y = 0.0;
  cam->Z = -6.0;
  cam->Pitch = 0.0;
  cam->Pan = 0.0;
  cam->Roll = 0.0;
  light = plLightSet(plLightCreate(), PL_LIGHT_VECTOR, 0.0, 0.0, 0.0, 1.0, 1.0);

  memset(fb, 0, sizeof(fb));
  plRenderBegin(cam);
  plRenderLight(light);
  plRenderObj(box);
  plRenderEnd();

  for (px = 0; px < SW * SH; px++)
    if (fb[px]) d++;
  *drawn = d;

  plLightDelete(light);
  plCamDelete(cam);
  plObjDelete(box);
  return fnv1a(fb, sizeof(fb));
}

struct scene {
  const char *name;
  pl_Mat *mat;
  unsigned long long golden;
};

int main(void) {
  pl_Mat *flat, *gouraud, *texaff, *envmax;
  pl_Mat *materials[5];
  pl_Texture *tex;
  struct scene scenes[4];
  int i, rc = 0;

  tex = plReadPCXTex("tests/models/cube.pcx", 1, 1);
  if (!tex) { fprintf(stderr, "golden: could not load texture\n"); return 1; }

  flat = plMatCreate();
  flat->NumGradients = 100;
  flat->ShadeType = PL_SHADE_FLAT;

  gouraud = plMatCreate();
  gouraud->NumGradients = 100;
  gouraud->ShadeType = PL_SHADE_GOURAUD;

  texaff = plMatCreate();
  texaff->NumGradients = 1;
  texaff->ShadeType = PL_SHADE_NONE;
  texaff->Texture = tex;
  texaff->PerspectiveCorrect = 0;

  /* Texture + environment combined with PL_TEXENV_MAX. This exercises the
     texture-environment palette builder (mat.c _plGenerateTextureEnvPalette);
     a regression in its MAX case changes this scene's hash. Environment
     coordinates come from the transformed vertex normals, which are posed by
     the precomputed matrix, so no runtime trig is involved. */
  envmax = plMatCreate();
  envmax->Texture = tex;
  envmax->Environment = tex;
  envmax->TexEnvMode = PL_TEXENV_MAX;
  envmax->EnvScaling = 1.0;

  materials[0] = flat;
  materials[1] = gouraud;
  materials[2] = texaff;
  materials[3] = envmax;
  materials[4] = 0;
  for (i = 0; i < 4; i++) plMatInit(materials[i]);
  plMatMakeOptPal(palette, 1, 255, materials, 4);
  palette[0] = palette[1] = palette[2] = 0;
  for (i = 0; i < 4; i++) plMatMapToPal(materials[i], palette, 0, 255);

  scenes[0].name = "flat";        scenes[0].mat = flat;    scenes[0].golden = 0xa3cc65eb24e214d8ULL;
  scenes[1].name = "gouraud";     scenes[1].mat = gouraud; scenes[1].golden = 0x8ee2259ad76cd325ULL;
  scenes[2].name = "tex-affine";  scenes[2].mat = texaff;  scenes[2].golden = 0xd36e9a9f9c52802bULL;
  scenes[3].name = "env-max";     scenes[3].mat = envmax;  scenes[3].golden = 0xe23305dd6ac16a06ULL;

  for (i = 0; i < 4; i++) {
    long drawn = 0;
    unsigned long long h = render_box(scenes[i].mat, &drawn);
    if (drawn <= 0) {
      fprintf(stderr, "golden: %s drew no pixels\n", scenes[i].name);
      rc = 1;
    }
    if (h != scenes[i].golden) {
      fprintf(stderr, "golden: %-10s MISMATCH got %016llx want %016llx (%ld px)\n",
              scenes[i].name, h, scenes[i].golden, drawn);
      rc = 1;
    } else {
      printf("golden: %-10s ok %016llx (%ld px)\n", scenes[i].name, h, drawn);
    }
  }

  plMatDelete(flat);
  plMatDelete(gouraud);
  plMatDelete(texaff);
  plMatDelete(envmax);
  plTexDelete(tex);

  if (rc) return 1;
  printf("golden: all scenes match\n");
  return 0;
}
