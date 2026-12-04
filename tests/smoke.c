/* smoke.c: headless smoke test for the Plush 3D library.

   Renders a single frame of a rotating box into an in-memory framebuffer,
   with no graphics backend, then checks that the renderer actually drew
   something and cleans up. Exits 0 on success, 1 on failure.
*/

#include <stdio.h>
#include <string.h>

#include <plush.h>

#define SW 320
#define SH 200

int main() {
  pl_uChar framebuffer[SW * SH];
  pl_uChar palette[768];
  pl_Mat *mat;
  pl_Mat *materials[2];
  pl_Obj *cube;
  pl_Cam *camera;
  pl_Light *light;
  long drawn;
  int i;

  mat = plMatCreate();
  if (!mat) {
    fprintf(stderr, "smoke: plMatCreate failed\n");
    return 1;
  }
  mat->NumGradients = 100;
  mat->ShadeType = PL_SHADE_FLAT;
  plMatInit(mat);

  materials[0] = mat;
  materials[1] = 0;
  plMatMakeOptPal(palette, 1, 255, materials, 1);
  palette[0] = palette[1] = palette[2] = 0;
  plMatMapToPal(mat, palette, 0, 255);

  cube = plMakeBox(100.0, 100.0, 100.0, mat);
  if (!cube) {
    fprintf(stderr, "smoke: plMakeBox failed\n");
    return 1;
  }
  cube->Xa = 30.0;
  cube->Ya = 20.0;
  cube->Za = 10.0;

  camera = plCamCreate(SW, SH, SW * 3.0 / (SH * 4.0), 90.0, framebuffer, NULL);
  if (!camera) {
    fprintf(stderr, "smoke: plCamCreate failed\n");
    return 1;
  }
  camera->Z = -300;

  light = plLightSet(plLightCreate(), PL_LIGHT_VECTOR, 0.0, 0.0, 0.0, 1.0, 1.0);
  if (!light) {
    fprintf(stderr, "smoke: plLightCreate failed\n");
    return 1;
  }

  memset(framebuffer, 0, sizeof(framebuffer));
  plRenderBegin(camera);
  plRenderLight(light);
  plRenderObj(cube);
  plRenderEnd();

  /* The box faces the camera, so a flat-shaded render must set some pixels. */
  drawn = 0;
  for (i = 0; i < SW * SH; i++)
    if (framebuffer[i]) drawn++;

  plLightDelete(light);
  plCamDelete(camera);
  plObjDelete(cube);
  plMatDelete(mat);

  if (drawn == 0) {
    fprintf(stderr, "smoke: renderer drew no pixels\n");
    return 1;
  }

  printf("smoke: ok, %ld pixels drawn\n", drawn);
  return 0;
}
