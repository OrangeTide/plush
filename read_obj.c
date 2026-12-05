/* read_obj.c
 * Created by Jon Mayo on 7/26/06.
 * This software is PUBLIC DOMAIN as of July 2006. No copyright is claimed.
 * - Jon Mayo <jmayo@rm-f.net> */
/* Reads a subset of the Wavefront OBJ model format into a Plush pl_Obj.
   Vertices (v) and faces (f) are read. Faces may use v, v/vt, v/vt/vn, or
   v//vn references; only the vertex index is used. Polygons are fan
   triangulated. Texture and normal coordinates (vt, vn), groups (g, o), and
   all other record types are ignored. */

#include "plush.h"

#include <ctype.h>

#define PL_OBJ_MAX_LINE       1024
#define PL_OBJ_MAX_FACE_VERTS 256   /* generous cap; larger faces are rejected */

/* Count the whitespace-separated vertex references on a face line. Returns the
   count, or -1 if the face has more references than we will handle. */
static pl_sInt _plOBJCountFaceVerts(char *s) {
  pl_sInt n = 0;
  while (*s) {
    while (isspace((unsigned char) *s)) s++;
    if (!*s) break;
    n++;
    if (n > PL_OBJ_MAX_FACE_VERTS) return -1;
    while (*s && !isspace((unsigned char) *s)) s++;
  }
  return n;
}

/* Parse the vertex indices from a face line into out[], resolving OBJ's
   1-based and negative (relative) indices to 0-based using the total vertex
   count. Returns the number parsed, or -1 on a malformed or out-of-range
   reference, or a face with too many vertices. */
static pl_sInt _plOBJParseFace(char *s, pl_sInt32 *out, pl_sInt32 numVertices) {
  pl_sInt n = 0;
  char *tmp;
  while (*s) {
    long v;
    while (isspace((unsigned char) *s)) s++;
    if (!*s) break;
    if (n >= PL_OBJ_MAX_FACE_VERTS) return -1;
    v = strtol(s, &tmp, 10);
    if (s == tmp) return -1;             /* no leading integer */
    if (v < 0) v += numVertices;         /* relative index */
    else v -= 1;                         /* 1-based to 0-based */
    if (v < 0 || v >= numVertices) return -1;
    out[n++] = (pl_sInt32) v;
    s = tmp;                             /* skip the rest (/vt/vn) of the token */
    while (*s && !isspace((unsigned char) *s)) s++;
  }
  return n;
}

pl_Obj *plReadOBJObj(char *fn, pl_Mat *m) {
  FILE *f;
  pl_Obj *obj;
  char line[PL_OBJ_MAX_LINE];
  char *idx, *cmd;
  pl_sInt32 numVertices = 0, numFaces = 0;
  pl_sInt32 vi, fi;

  if ((f = fopen(fn, "r")) == NULL) return 0;

  /* First pass: count vertices and triangles. A face with k vertices becomes
     k-2 triangles under fan triangulation. */
  while (fgets(line, sizeof(line), f) != NULL) {
    idx = line;
    while (isspace((unsigned char) *idx)) idx++;
    if (*idx == '#' || !*idx) continue;
    cmd = idx;
    while (*idx && !isspace((unsigned char) *idx)) idx++;
    if (*idx) *idx++ = 0;
    if (!strcmp(cmd, "v")) {
      numVertices++;
    } else if (!strcmp(cmd, "f")) {
      pl_sInt nv = _plOBJCountFaceVerts(idx);
      if (nv < 0) { fclose(f); return 0; }
      if (nv >= 3) numFaces += nv - 2;
    }
  }

  obj = plObjCreate(numVertices, numFaces);
  if (!obj) { fclose(f); return 0; }

  /* Second pass: fill in vertices and faces. */
  rewind(f);
  vi = 0;
  fi = 0;
  while (fgets(line, sizeof(line), f) != NULL) {
    idx = line;
    while (isspace((unsigned char) *idx)) idx++;
    if (*idx == '#' || !*idx) continue;
    cmd = idx;
    while (*idx && !isspace((unsigned char) *idx)) idx++;
    if (*idx) *idx++ = 0;
    if (!strcmp(cmd, "v")) {
      double x, y, z;
      char *tmp;
      x = strtod(idx, &tmp); if (idx == tmp) goto error; idx = tmp;
      y = strtod(idx, &tmp); if (idx == tmp) goto error; idx = tmp;
      z = strtod(idx, &tmp); if (idx == tmp) goto error;
      if (vi >= numVertices) goto error;
      obj->Vertices[vi].x = (pl_Float) x;
      obj->Vertices[vi].y = (pl_Float) y;
      obj->Vertices[vi].z = (pl_Float) z;
      vi++;
    } else if (!strcmp(cmd, "f")) {
      pl_sInt32 verts[PL_OBJ_MAX_FACE_VERTS];
      pl_sInt nv, k;
      nv = _plOBJParseFace(idx, verts, numVertices);
      if (nv < 0) goto error;
      for (k = 1; k + 1 < nv; k++) {
        if (fi >= numFaces) goto error;
        obj->Faces[fi].Vertices[0] = obj->Vertices + verts[0];
        obj->Faces[fi].Vertices[1] = obj->Vertices + verts[k];
        obj->Faces[fi].Vertices[2] = obj->Vertices + verts[k + 1];
        obj->Faces[fi].Material = m;
        fi++;
      }
    }
    /* vt, vn, g, o, and all other record types are ignored. */
  }

  fclose(f);
  plObjCalcNormals(obj);
  return obj;

  error:
  plObjDelete(obj);
  fclose(f);
  return 0;
}
