/* screenshots.c: render the images used in README.md.

   Standalone tool, not part of the library build. Renders a few scenes to
   8bpp framebuffers, expands them through their palettes, and writes P6 PPM
   files (shot_sphere.ppm, shot_torus.ppm, shot_textured.ppm).

   Build, run, and convert from the repository root:
       make
       cc -O2 -I. docs/screenshots.c -o screenshots libplush.a -lm
       ./screenshots
       for s in sphere torus textured; do \
           convert shot_$s.ppm -strip docs/img/$s.png; done
       rm shot_*.ppm
   (pnmtopng works in place of ImageMagick convert.)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <plush.h>

#define W 600
#define H 450

static pl_uChar fb[W * H];
static pl_uChar pal[768];

static void write_ppm(const char *name) {
  FILE *f = fopen(name, "wb");
  int i;
  if (!f) { perror(name); exit(1); }
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  for (i = 0; i < W * H; i++) {
    pl_uChar c = fb[i];
    fputc(pal[c * 3], f);
    fputc(pal[c * 3 + 1], f);
    fputc(pal[c * 3 + 2], f);
  }
  fclose(f);
  printf("wrote %s\n", name);
}

static pl_Cam *make_cam(void) {
  return plCamCreate(W, H, (pl_Float) W * 3.0 / ((pl_Float) H * 4.0), 70.0,
                     fb, NULL);
}

/* A Gouraud-shaded torus, framed with an angled camera. */
static void shot_torus(void) {
  pl_Mat *m, *mats[2];
  pl_Obj *o;
  pl_Cam *cam;
  pl_Light *l1, *l2;

  m = plMatCreate();
  m->ShadeType = PL_SHADE_GOURAUD;
  m->NumGradients = 220;
  m->Ambient[0] = 26; m->Ambient[1] = 24; m->Ambient[2] = 30;
  m->Diffuse[0] = 200; m->Diffuse[1] = 120; m->Diffuse[2] = 110;
  m->Specular[0] = 160; m->Specular[1] = 160; m->Specular[2] = 160;
  m->Shininess = 4;
  mats[0] = m; mats[1] = 0;
  plMatInit(m);
  plMatMakeOptPal(pal, 1, 255, mats, 1);
  pal[0] = pal[1] = pal[2] = 0;
  plMatMapToPal(m, pal, 0, 255);

  o = plMakeTorus(0.5, 1.0, 32, 18, m);

  /* Angle the camera for a three-quarter view of the ring. */
  cam = make_cam();
  cam->X = 0.0;
  cam->Y = 1.6;
  cam->Z = -2.6;
  plCamSetTarget(cam, 0.0, 0.0, 0.0);

  l1 = plLightSet(plLightCreate(), PL_LIGHT_VECTOR, 0.5, 0.6, -1.0, 0.8, 1.0);
  l2 = plLightSet(plLightCreate(), PL_LIGHT_VECTOR, -0.7, -0.3, -0.4, 0.25, 1.0);

  memset(fb, 0, sizeof(fb));
  plRenderBegin(cam);
  plRenderLight(l1);
  plRenderLight(l2);
  plRenderObj(o);
  plRenderEnd();
  write_ppm("shot_torus.ppm");

  plLightDelete(l1); plLightDelete(l2);
  plCamDelete(cam); plObjDelete(o); plMatDelete(m);
}

/* A smooth-shaded sphere, to show Gouraud gradients. */
static void shot_sphere(void) {
  pl_Mat *m, *mats[2];
  pl_Obj *o;
  pl_Cam *cam;
  pl_Light *l;

  m = plMatCreate();
  m->ShadeType = PL_SHADE_GOURAUD;
  m->NumGradients = 220;
  m->Ambient[0] = 15; m->Ambient[1] = 20; m->Ambient[2] = 25;
  m->Diffuse[0] = 90; m->Diffuse[1] = 160; m->Diffuse[2] = 220;
  m->Specular[0] = 180; m->Specular[1] = 180; m->Specular[2] = 180;
  m->Shininess = 4;
  mats[0] = m; mats[1] = 0;
  plMatInit(m);
  plMatMakeOptPal(pal, 1, 255, mats, 1);
  pal[0] = pal[1] = pal[2] = 0;
  plMatMapToPal(m, pal, 0, 255);

  o = plMakeSphere(1.0, 24, 18, m);
  o->Xa = 0; o->Ya = 0;

  cam = make_cam();
  cam->Z = -3.2;
  cam->Pitch = 0; cam->Pan = 0; cam->Roll = 0;

  l = plLightSet(plLightCreate(), PL_LIGHT_VECTOR, 50.0, 60.0, -80.0, 1.0, 1.0);

  memset(fb, 0, sizeof(fb));
  plRenderBegin(cam);
  plRenderLight(l);
  plRenderObj(o);
  plRenderEnd();
  write_ppm("shot_sphere.ppm");

  plLightDelete(l);
  plCamDelete(cam); plObjDelete(o); plMatDelete(m);
}

/* A texture-mapped box, to show texturing. */
static void shot_textured(void) {
  pl_Mat *m, *mats[2];
  pl_Texture *tex;
  pl_Obj *o;
  pl_Cam *cam;
  pl_Light *l;

  tex = plReadPCXTex("examples/plushtst/texture1.pcx", 1, 1);
  if (!tex) { fprintf(stderr, "could not load texture\n"); exit(1); }

  m = plMatCreate();
  m->ShadeType = PL_SHADE_NONE;
  m->Texture = tex;
  m->PerspectiveCorrect = 8;
  mats[0] = m; mats[1] = 0;
  plMatInit(m);
  plMatMakeOptPal(pal, 1, 255, mats, 1);
  pal[0] = pal[1] = pal[2] = 0;
  plMatMapToPal(m, pal, 0, 255);

  o = plMakeBox(1.4, 1.4, 1.4, m);
  o->Xa = 25; o->Ya = 35; o->Za = 8;

  cam = make_cam();
  cam->Z = -4.0;
  cam->Pitch = 0; cam->Pan = 0; cam->Roll = 0;

  l = plLightSet(plLightCreate(), PL_LIGHT_VECTOR, 0.0, 0.0, -1.0, 1.0, 1.0);

  memset(fb, 0, sizeof(fb));
  plRenderBegin(cam);
  plRenderLight(l);
  plRenderObj(o);
  plRenderEnd();
  write_ppm("shot_textured.ppm");

  plLightDelete(l);
  plCamDelete(cam); plObjDelete(o); plMatDelete(m); plTexDelete(tex);
}

int main(void) {
  shot_sphere();
  shot_torus();
  shot_textured();
  return 0;
}
