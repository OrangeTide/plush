/* loaders.c: load every supported asset format and render each result.

   Each geometry format is loaded from a small public-domain fixture under
   tests/models/: the same unit cube (8 vertices, 12 triangles) in Jaw3D,
   Wavefront OBJ, ASCII COB, and 3DS, plus a 16x16 PCX texture. See
   tests/models/README.md. The test checks the parsed counts, confirms the
   vertex coordinates are finite, and renders each model headless to confirm
   it draws. Because the 3DS and PCX fixtures are binary little-endian files
   decoded by byte-wise readers, loading them correctly also exercises the
   library's endian neutrality. Exits 0 on success, 1 on failure.
*/

#include <stdio.h>
#include <string.h>
#include <math.h>

#include <plush.h>

#define SW 160
#define SH 120
#define EXPECT_VERTS 8
#define EXPECT_FACES 12

static pl_uChar framebuffer[SW * SH];
static pl_uChar palette[768];
static pl_Mat *g_mat;

static int fail(const char *msg) {
  fprintf(stderr, "loaders: %s\n", msg);
  return 1;
}

/* Render one object centered at the origin and return the pixel count. */
static long render_count(pl_Obj *obj) {
  pl_Cam *cam;
  pl_Light *light;
  long drawn = 0;
  int px;

  cam = plCamCreate(SW, SH, SW * 3.0 / (SH * 4.0), 90.0, framebuffer, NULL);
  cam->X = 0.0;
  cam->Y = 0.0;
  cam->Z = -6.0;
  plCamSetTarget(cam, 0.0, 0.0, 0.0);
  light = plLightSet(plLightCreate(), PL_LIGHT_VECTOR, 0.0, 0.0, 0.0, 1.0, 1.0);

  memset(framebuffer, 0, sizeof(framebuffer));
  plRenderBegin(cam);
  plRenderLight(light);
  plRenderObj(obj);
  plRenderEnd();

  for (px = 0; px < SW * SH; px++)
    if (framebuffer[px]) drawn++;

  plLightDelete(light);
  plCamDelete(cam);
  return drawn;
}

/* Check a loaded model and render it. Consumes obj (deletes it). */
static int check_obj(const char *tag, pl_Obj *obj) {
  pl_uInt32 i;
  long drawn;

  if (!obj) {
    fprintf(stderr, "loaders: %s: load failed\n", tag);
    return 1;
  }
  if (obj->NumVertices != EXPECT_VERTS || obj->NumFaces != EXPECT_FACES) {
    fprintf(stderr, "loaders: %s: unexpected %u/%u (want %d/%d)\n", tag,
            (unsigned) obj->NumVertices, (unsigned) obj->NumFaces,
            EXPECT_VERTS, EXPECT_FACES);
    plObjDelete(obj);
    return 1;
  }
  for (i = 0; i < obj->NumVertices; i++) {
    if (!isfinite(obj->Vertices[i].x) || !isfinite(obj->Vertices[i].y) ||
        !isfinite(obj->Vertices[i].z)) {
      fprintf(stderr, "loaders: %s: non-finite vertex coordinate\n", tag);
      plObjDelete(obj);
      return 1;
    }
  }

  drawn = render_count(obj);
  plObjDelete(obj);
  if (drawn <= 0) {
    fprintf(stderr, "loaders: %s: rendered no pixels\n", tag);
    return 1;
  }
  printf("loaders: %s ok (%d/%d, %ld px)\n", tag, EXPECT_VERTS, EXPECT_FACES,
         drawn);
  return 0;
}

int main(void) {
  pl_Mat *materials[2];
  pl_Texture *tex;
  int rc = 0;

  g_mat = plMatCreate();
  g_mat->NumGradients = 100;
  g_mat->ShadeType = PL_SHADE_FLAT;
  plMatInit(g_mat);
  materials[0] = g_mat;
  materials[1] = 0;
  plMatMakeOptPal(palette, 1, 255, materials, 1);
  palette[0] = palette[1] = palette[2] = 0;
  plMatMapToPal(g_mat, palette, 0, 255);

  rc |= check_obj("jaw", plReadJAWObj("tests/models/cube.jaw", g_mat));
  rc |= check_obj("obj", plReadOBJObj("tests/models/cube.obj", g_mat));
  rc |= check_obj("cob", plReadCOBObj("tests/models/cube.cob", g_mat));
  rc |= check_obj("3ds", plRead3DSObj("tests/models/cube.3ds", g_mat));

  tex = plReadPCXTex("tests/models/cube.pcx", 1, 1);
  if (!tex) {
    rc |= fail("pcx: load failed");
  } else {
    if (tex->iWidth != 64 || tex->iHeight != 64)
      rc |= fail("pcx: unexpected dimensions");
    else if (tex->NumColors != 16)
      rc |= fail("pcx: unexpected color count");
    else
      printf("loaders: pcx ok (%ux%u, %u colors)\n", tex->iWidth,
             tex->iHeight, tex->NumColors);
    plTexDelete(tex);
  }

  plMatDelete(g_mat);
  if (rc) return fail("one or more fixtures failed");
  printf("loaders: all formats ok\n");
  return 0;
}
