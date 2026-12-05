# HARDEN ledger: plush asset loaders

The source of truth. One finding per row in the fenced `harden` block below, nine
tab-separated columns. `HARDEN-REPORT.md` is generated from this file, never the other
way around. A row with no falsifier is refused; a closed row is never deleted.

Columns: `id  sev  state  area  claim  where  falsifier  back  fwd`

Severity: BLOCK (breaks a stated contract) · HOLD (needs a human) · WARN (a genuine
weakness) · NOTE (small or informational) · OPP (an opportunity). State: OPEN · FIXED ·
ACCEPTED · RETIRED.

```harden
id	sev	state	area	claim	where	falsifier	back	fwd
H-001	WARN	FIXED	loaders	A 3DS face can name a vertex index past the vertex array, or omit the vertex list, and the trimesh reader resolves and dereferences it: an out-of-bounds read in the reader and an out-of-bounds write in plObjCalcNormals	read_3ds.c:132;obj.c:160	HARDEN/harness/loaders_h.c: ./loaders_h 3ds-faceidx <dir> prints survived with no ASan report	HARDEN/loaders.md#H-001	commit:9abddfa
H-002	WARN	FIXED	loaders	Nested container chunks recurse the chunk reader once per level with no cap, so a crafted file exhausts the stack	read_3ds.c:227	./loaders_h 3ds-recurse <dir> prints survived (no stack-overflow)	HARDEN/loaders.md#H-002	commit:9abddfa
H-003	NOTE	FIXED	loaders	The 3DS vertex/face calloc results are used unchecked, and plObjCalcNormals runs its vertex loop once on a zero-vertex object through a do/while, dereferencing a null Vertices	read_3ds.c:159;obj.c:173	calloc results are null-checked and the vertex-normal loop is while(i--), which does not run at count 0	HARDEN/loaders.md#H-003	commit:9abddfa
H-004	WARN	FIXED	loaders	A COB face names a vertex or texture-vertex index out of range and the reader uses it as obj->Vertices+p / MappingVertices[m*2]: an out-of-bounds write via plObjCalcNormals and an out-of-bounds heap read	read_cob.c:137;read_cob.c:165	./loaders_h cob-faceidx <dir> prints survived with no ASan report	HARDEN/loaders.md#H-004	commit:9abddfa
H-005	WARN	FIXED	loaders	The COB polygon branch parses into long p[16]/m[16] but fans to p[i-1] with the vertex count i only checked >=3, so a face declaring more than 16 vertices reads past the stack arrays	read_cob.c:150;read_cob.c:164	./loaders_h cob-poly <dir> prints survived (no UBSan out-of-bounds report at read_cob.c)	HARDEN/loaders.md#H-005	commit:9abddfa
H-006	WARN	FIXED	loaders	numFaces += i-3 accumulates with i and the element counts unbounded, overflowing the face count into a small allocation the fill loop overruns; the second-pass sscanf for i is unchecked	read_cob.c:65;read_cob.c:126	counts are rejected outside (0,PL_COB_MAX_ELEMENTS], the per-face count is capped at 16, and the second-pass sscanf return is checked	HARDEN/loaders.md#H-006	commit:9abddfa
H-007	WARN	FIXED	loaders	A JAW tri line names vertex indices with no bound, used as obj->Vertices+a: an out-of-bounds write via plObjCalcNormals; the sscanf returns are unchecked so a malformed line carries stale indices	read_jaw.c:54;read_jaw.c:63	./loaders_h jaw-faceidx <dir> prints survived with no ASan report	HARDEN/loaders.md#H-007	commit:9abddfa
H-008	WARN	FIXED	loaders	PCX width = ex-sx+1 with no check that ex>=sx underflows to zero or wraps; the allocation is then zero or too small and the RLE decode writes width*height bytes past it	read_pcx.c:110	./loaders_h pcx-dim <dir> prints survived (no UBSan heap write at read_pcx.c:130)	HARDEN/loaders.md#H-008	commit:9abddfa
H-009	NOTE	FIXED	loaders	The PCX rescale target malloc((1<<nx)*(1<<ny)) multiplies in int with nx,ny up to 17, so the size can overflow before the allocation (reasoned, not run: reaching it needs a near-maximum image whose first allocation already fails)	read_pcx.c:32	the rescale size multiply is done in size_t (the operands are cast)	HARDEN/loaders.md#H-009	commit:9abddfa
H-010	NOTE	FIXED	docs	The repository has no SECURITY.md, so a finder has no stated private channel and may disclose a vulnerability in a public issue	SECURITY.md	a SECURITY.md exists giving a private reporting route	HARDEN/loaders.md#H-010	commit:HEAD
H-011	OPP	FIXED	repo	The loader falsifiers exist but nothing runs them automatically, so a reintroduced loader bug is not caught until someone reruns them by hand	.github/workflows/ci.yml	the loader-sanitizers CI job builds loaders_h under ASan+UBSan and runs every mode, failing on any sanitizer report	HARDEN/loaders.md#H-011	commit:HEAD
```

## Round log

- 2026-12-05, round 1 at 9abddfa (loaders reviewed at 4a2b47c): 11 rows (7 WARN, 3 NOTE,
  1 OPP); all 11 addressed this round (H-001..H-010 code and docs fixes, H-011 the
  loader-sanitizers CI job). Harnesses in
  `HARDEN/harness/loaders_h.c`, built against the real `read_3ds.c`, `read_cob.c`,
  `read_jaw.c`, `read_obj.c`, `read_pcx.c`, `obj.c`, `math.c` under ASan+UBSan; six modes,
  all reproduced on the unfixed code and all print `survived` on the fix. H-006 and H-009
  were reasoned from the lines, not run (their triggers need near-2^31 counts or a
  near-maximum image); their falsifiers are written against the guard instead. Not checked
  this round: the rasterizers and the render path that consume a loaded object (`render.c`,
  `clip.c`, `pf_*.c`) beyond the normal-calculation entry; `plReadPCXTex` palette handling
  past the dimension and allocation path; 32-bit `size_t` behaviour of the element-count
  bounds (reasoned to be safe, not run under `-m32` ASan); and whether the clamp-to-zero
  recovery in the 3DS/COB/JAW readers is the behaviour a caller wants versus rejecting the
  file outright (a design choice left to the maintainer).
