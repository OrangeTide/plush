/* readers.c: round-trip test for the asset readers.

   Loads a 3DS model and a PCX texture from the bundled example assets,
   checks the parsed results, confirms the loaded vertex coordinates are
   sane (a byte-swapped float would be wildly out of range, so this also
   guards endian neutrality), then frames a camera on the model and renders
   one headless frame. Exits 0 on success, 1 on failure.
*/

#include <stdio.h>
#include <string.h>
#include <math.h>

#include <plush.h>

#define OBJ_FILE "examples/plushtst/object1.3ds"
#define TEX_FILE "examples/plushtst/texture1.pcx"

/* Known contents of the bundled assets. */
#define EXPECT_VERTS 114
#define EXPECT_FACES 224
#define EXPECT_TEXW  512
#define EXPECT_TEXH  512

#define SW 320
#define SH 200

static int fail(const char *msg) {
  fprintf(stderr, "readers: %s\n", msg);
  return 1;
}

int main(void) {
  pl_uChar framebuffer[SW * SH];
  pl_uChar palette[768];
  pl_Mat *mat;
  pl_Mat *materials[2];
  pl_Obj *obj;
  pl_Texture *tex;
  pl_Cam *camera;
  pl_Light *light;
  pl_Float minx, miny, minz, maxx, maxy, maxz;
  pl_Float cx, cy, cz, extent, e;
  long drawn;
  pl_uInt32 i;
  int px;

  mat = plMatCreate();
  mat->NumGradients = 100;
  mat->ShadeType = PL_SHADE_FLAT;
  plMatInit(mat);
  materials[0] = mat;
  materials[1] = 0;
  plMatMakeOptPal(palette, 1, 255, materials, 1);
  palette[0] = palette[1] = palette[2] = 0;
  plMatMapToPal(mat, palette, 0, 255);

  /* 3DS model */
  obj = plRead3DSObj(OBJ_FILE, mat);
  if (!obj) return fail("could not load " OBJ_FILE);
  if (obj->NumVertices != EXPECT_VERTS) return fail("unexpected vertex count");
  if (obj->NumFaces != EXPECT_FACES) return fail("unexpected face count");

  /* Vertex coordinates must be finite and span a sane, non-degenerate box.
     Byte-swapped floats would land far outside this range. */
  minx = maxx = obj->Vertices[0].x;
  miny = maxy = obj->Vertices[0].y;
  minz = maxz = obj->Vertices[0].z;
  for (i = 0; i < obj->NumVertices; i++) {
    pl_Float x = obj->Vertices[i].x, y = obj->Vertices[i].y,
             z = obj->Vertices[i].z;
    if (!isfinite(x) || !isfinite(y) || !isfinite(z))
      return fail("non-finite vertex coordinate");
    if (x < minx) minx = x;
    if (x > maxx) maxx = x;
    if (y < miny) miny = y;
    if (y > maxy) maxy = y;
    if (z < minz) minz = z;
    if (z > maxz) maxz = z;
  }
  extent = maxx - minx;
  e = maxy - miny; if (e > extent) extent = e;
  e = maxz - minz; if (e > extent) extent = e;
  if (!(extent > 0.0) || extent > 1.0e6)
    return fail("vertex coordinates out of sane range");

  /* PCX texture */
  tex = plReadPCXTex(TEX_FILE, 1, 1);
  if (!tex) return fail("could not load " TEX_FILE);
  if (tex->iWidth != EXPECT_TEXW || tex->iHeight != EXPECT_TEXH)
    return fail("unexpected texture dimensions");
  if (tex->NumColors == 0) return fail("texture has no colors");

  /* Frame the camera on the model and render one frame. */
  cx = (minx + maxx) * 0.5;
  cy = (miny + maxy) * 0.5;
  cz = (minz + maxz) * 0.5;
  camera = plCamCreate(SW, SH, SW * 3.0 / (SH * 4.0), 90.0, framebuffer, NULL);
  camera->X = cx;
  camera->Y = cy;
  camera->Z = cz - extent * 2.0;
  plCamSetTarget(camera, cx, cy, cz);
  light = plLightSet(plLightCreate(), PL_LIGHT_VECTOR, 0.0, 0.0, 0.0, 1.0, 1.0);

  memset(framebuffer, 0, sizeof(framebuffer));
  plRenderBegin(camera);
  plRenderLight(light);
  plRenderObj(obj);
  plRenderEnd();

  drawn = 0;
  for (px = 0; px < SW * SH; px++)
    if (framebuffer[px]) drawn++;

  printf("readers: ok, 3ds=%u/%u verts/faces, pcx=%ux%u, %ld pixels drawn\n",
         (unsigned) obj->NumVertices, (unsigned) obj->NumFaces,
         tex->iWidth, tex->iHeight, drawn);

  plLightDelete(light);
  plCamDelete(camera);
  plObjDelete(obj);
  plTexDelete(tex);
  plMatDelete(mat);

  if (drawn == 0) return fail("loaded model rendered no pixels");
  return 0;
}
