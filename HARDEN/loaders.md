# Loaders review: plush @ 4a2b47c..9abddfa

Scope: `read_3ds.c`, `read_cob.c`, `read_jaw.c`, `read_obj.c`, `read_pcx.c`, plus
`obj.c` (`plObjCreate`, `plObjCalcNormals`), which the readers hand their results to.
These parse untrusted asset files: 3DS is a binary chunk format, COB and JAW are
text, OBJ is text, PCX is a binary RLE image. The review read the code at 4a2b47c
and reproduced each finding with the harness below; the fixes landed at 9abddfa.

Harness: `HARDEN/harness/loaders_h.c` compiles the real reader sources together with
`obj.c` and `math.c` under AddressSanitizer and UndefinedBehaviorSanitizer, crafts a
hostile file per mode, and calls the matching reader. Build line and expected output
are in `HARDEN/harness/README.md`.

## Observed

Facts, with `file:line` at 4a2b47c. No judgment here.

### What is trusted from the file

- `read_3ds.c:183-185` the face-list reader stores raw 16-bit vertex indices from
  the file as placeholder pointers; `read_3ds.c:132-140` the trimesh reader adds them
  to `obj->Vertices` and dereferences `->xformedx/y` with no range check.
- `read_3ds.c:159` vertex-list `calloc` result assigned and used without a null check;
  `read_3ds.c:176` same for the face list.
- `read_3ds.c:119-122,227-248` chunk reading recurses: `_pl3DSChunkReader` calls a
  container's reader, which calls `_pl3DSChunkReader` again; nesting is driven by the
  file with no depth limit.
- `read_cob.c:137-146` triangle vertex indices `p1..p3` and texture indices `m1..m3`
  from `sscanf` are used as `obj->Vertices + p` and `MappingVertices[m*2]` with no
  bound; `read_cob.c:165-174` same in the polygon branch.
- `read_cob.c:150,164-167` the polygon branch declares `long p[16], m[16]` but the fan
  loop indexes `p[i2+1]` up to `p[i-1]`, where `i` (the vertex count) is only checked
  `>= 3` (`read_cob.c:67`), never bounded above.
- `read_cob.c:71` `numFaces += i-3` accumulates with `i` unbounded; `read_cob.c:126`
  the second-pass `sscanf` for `i` does not check its return.
- `read_jaw.c:65-68` triangle indices `a,b,c` from `sscanf` are used as
  `obj->Vertices + a` with no bound; `read_jaw.c:54,65` the `sscanf` returns are
  unchecked, so a malformed line leaves the values unset.
- `read_pcx.c:110-111` `*width = ex - sx + 1` from 16-bit header fields, no check that
  `ex >= sx`; `read_pcx.c:114` `malloc((*width)*(*height))` is `int`-typed;
  `read_pcx.c:118-134` the RLE decode writes `*width` bytes per row for `*height` rows.
- `read_pcx.c:32` rescale target `malloc((1<<nx)*(1<<ny))` is `int`-typed, with `nx,ny`
  up to 17.
- `obj.c:173-176` the vertex-normal loop is a `do/while(--i)`, so it runs once even when
  `NumVertices == 0`, dereferencing a null `Vertices`.
- `obj.c:160-168` `plObjCalcNormals` writes through `f->Vertices[0..2]` (`->nx += ...`),
  so an out-of-range face index is an out-of-bounds write, not only a read.

### What holds (checked, found sound)

- `read_obj.c` is the reference the others were brought up to. It validates every face
  index against `numVertices` (`read_obj.c:48`), resolves 1-based and negative indices,
  caps a face at `PL_OBJ_MAX_FACE_VERTS` with a matching stack buffer
  (`read_obj.c:16,43,110`), checks every `strtol`/`strtod`, and bounds both `vi` and
  `fi` against the counted totals (`read_obj.c:104,115`). Fed the crafted analogues it
  returns null cleanly.
- The byte readers `_pl3DSReadWord`/`_pl3DSReadDWord` assemble values endian-neutrally
  and no longer shift a signed `fgetc` (fixed earlier, db7a3dc).

### Harness runs (at 4a2b47c, before the fix)

    3ds-faceidx  AddressSanitizer: SEGV   read_3ds.c:135 _pl3DSTriMeshReader
    3ds-recurse  AddressSanitizer: stack-overflow
    cob-faceidx  AddressSanitizer: SEGV   obj.c:151 plObjCalcNormals
    cob-poly     UBSan: index 16 out of bounds for 'long int [16]'  read_cob.c:166
    jaw-faceidx  AddressSanitizer: SEGV   obj.c:150 plObjCalcNormals
    pcx-dim      UBSan: store ... insufficient space for 'pl_uChar'  read_pcx.c:130

At 9abddfa every mode prints `survived` with no sanitizer report, and the normal test
suite (valid fixtures, golden hashes) is unchanged.

## Judged

### H-001 (WARN) 3DS face vertex indices are not range-checked

- Claim: a 3DS face can name a vertex index past the vertex array, or the vertex list
  can be absent, and the trimesh reader resolves and dereferences the index, an
  out-of-bounds read in the reader and an out-of-bounds write in `plObjCalcNormals`.
- Lines: `read_3ds.c:132-140`; `obj.c:160-168`.
- Scenario: a one-vertex trimesh whose single face names vertex 5000. Reproduced,
  `loaders_h 3ds-faceidx`.
- Falsifier: `loaders_h 3ds-faceidx` prints `survived` with no ASan report.
- Fix shape: fold out-of-range indices to 0, drop all faces when no vertices were read.

### H-002 (WARN) 3DS chunk nesting drives unbounded recursion

- Claim: nested container chunks recurse `_pl3DSChunkReader` once per level with no cap,
  so a crafted file exhausts the stack.
- Lines: `read_3ds.c:227-270`.
- Scenario: 300,000 nested `0x3D3D` chunks. Reproduced, `loaders_h 3ds-recurse`
  (stack-overflow).
- Falsifier: `loaders_h 3ds-recurse` prints `survived`.
- Fix shape: a nesting depth cap (`PL_3DS_MAX_DEPTH`).

### H-003 (NOTE) 3DS allocation failures and zero-vertex objects dereference null

- Claim: the vertex/face `calloc` results are used without a null check, and
  `plObjCalcNormals` runs its vertex loop once on a zero-vertex object through a
  `do/while`, dereferencing a null `Vertices`.
- Lines: `read_3ds.c:159,176`; `obj.c:173-176`.
- Scenario: reasoned from the lines for the `calloc` case (hard to force the allocator
  to fail on demand); the zero-vertex `do/while` is reached by the H-001 input once
  faces are dropped.
- Falsifier: the `calloc` results are null-checked, and the vertex-normal loop is a
  `while (i--)` that does not run at count 0.
- Fix shape: check both `calloc` results; change the `do/while` to `while`.

### H-004 (WARN) COB vertex and texture indices are not range-checked

- Claim: a COB face names a vertex or texture-vertex index out of range and the reader
  uses it as `obj->Vertices + p` / `MappingVertices[m*2]`, an out-of-bounds write via
  `plObjCalcNormals` and an out-of-bounds heap read of the mapping array.
- Lines: `read_cob.c:137-146,165-174`.
- Scenario: a one-vertex mesh whose triangle names vertex 9999. Reproduced,
  `loaders_h cob-faceidx`.
- Falsifier: `loaders_h cob-faceidx` prints `survived`.
- Fix shape: clamp every vertex and mapping index into range before use.

### H-005 (WARN) COB polygon vertex count overruns a fixed stack array

- Claim: the polygon branch parses into `long p[16], m[16]` but fans to `p[i-1]`, and
  the vertex count `i` is only checked `>= 3`, so a face declaring more than 16
  vertices reads past the arrays on the stack.
- Lines: `read_cob.c:150,164-180`.
- Scenario: a face line `Face verts 20`. Reproduced, `loaders_h cob-poly` (UBSan).
- Falsifier: `loaders_h cob-poly` prints `survived`.
- Fix shape: reject a face with more than `PL_COB_MAX_FACE_VERTS` (16) vertices in both
  the count pass and the fill pass.

### H-006 (WARN) COB element counts can overflow into an undersized allocation

- Claim: `numFaces += i-3` accumulates with `i` and the element counts unbounded, so a
  crafted file can overflow the face count into a small `plObjCreate` allocation that
  the fill loop then overruns; the second-pass `sscanf` for `i` is also unchecked, so a
  malformed line leaves a stale count.
- Lines: `read_cob.c:65-73,121-139`.
- Scenario: reasoned from the lines (a real trigger needs counts near 2^31, impractical
  to run); the unchecked `sscanf` is checked directly.
- Falsifier: the counts are rejected outside `(0, PL_COB_MAX_ELEMENTS]`, the per-face
  count is capped at 16, and the second-pass `sscanf` return is checked.
- Fix shape: bound the counts, cap the per-face vertex count, check the `sscanf`.

### H-007 (WARN) JAW triangle indices are not range-checked

- Claim: a JAW `tri` line names vertex indices with no bound, used as
  `obj->Vertices + a`, an out-of-bounds write via `plObjCalcNormals`; the `sscanf`
  returns are unchecked, so a malformed line carries stale indices.
- Lines: `read_jaw.c:54,63-71`.
- Scenario: a one-vertex model whose triangle names vertex 9999. Reproduced,
  `loaders_h jaw-faceidx`.
- Falsifier: `loaders_h jaw-faceidx` prints `survived`.
- Fix shape: fold out-of-range indices to 0, guard the no-vertex case, initialise parsed
  values.

### H-008 (WARN) PCX window underflow yields a short buffer the decode overruns

- Claim: `*width = ex - sx + 1` with no check that `ex >= sx` lets the dimensions
  underflow to zero or wrap; the allocation is then zero or too small and the RLE decode
  writes `width*height` bytes past it.
- Lines: `read_pcx.c:110-134`.
- Scenario: a header with `sx=1, ex=0` (width 0) and height 10. Reproduced,
  `loaders_h pcx-dim` (UBSan heap write).
- Falsifier: `loaders_h pcx-dim` prints `survived`.
- Fix shape: reject `ex < sx || ey < sy`; do the size math in `size_t`.

### H-009 (NOTE) PCX rescale size is computed in int and can overflow

- Claim: the rescale target `malloc((1<<nx)*(1<<ny))` multiplies in `int` with `nx,ny`
  up to 17, so the size can overflow before the allocation.
- Lines: `read_pcx.c:32`.
- Scenario: reasoned from the lines; reaching it needs an image near the 16-bit maximum,
  whose first-pass allocation already fails, so it is not reproduced.
- Falsifier: the rescale size multiply is done in `size_t`.
- Fix shape: cast the operands to `size_t`.

### H-010 (NOTE) No private route to report a vulnerability

- Claim: the repository has no `SECURITY.md`, so a finder has no stated private channel
  and may open a public issue.
- Lines: repository root (absence).
- Scenario: not applicable, this is an absence.
- Falsifier: a `SECURITY.md` exists giving a private reporting route.
- Fix shape: add `SECURITY.md`.

### H-011 (OPP) Wire the loader harnesses into CI as a regression gate

- Claim: the falsifiers exist but nothing runs them automatically, so a reintroduced
  loader bug would not be caught until someone reruns them by hand.
- Lines: `.github/workflows/ci.yml` (absence of a sanitizer job).
- Scenario: not applicable, this is an opportunity.
- Falsifier: a CI job builds `loaders_h` under ASan+UBSan and runs every mode, failing on
  any sanitizer report.
- Fix shape: add a CI job that builds and runs the harness over all modes.
