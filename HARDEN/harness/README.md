# Loader falsifier harness

`loaders_h.c` reproduces the HARDEN loader findings and runs their falsifiers. It
compiles the real reader sources together with `obj.c` and `math.c` under the
sanitizers, so a mode exercises the actual code, not a copy. Each mode writes a
hostile input file into the temp directory it is given and calls the matching reader.

## Build

From the repository root:

    cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -I. \
      HARDEN/harness/loaders_h.c \
      read_3ds.c read_cob.c read_jaw.c read_obj.c read_pcx.c obj.c math.c \
      -o loaders_h -lm

## Run

    ./loaders_h <mode> <tmpdir>

`tmpdir` must be a writable directory for the crafted input files. The modes:

| mode | finding |
|------|---------|
| `3ds-faceidx` | H-001 3DS face vertex index past the vertex array |
| `3ds-recurse` | H-002 3DS unbounded chunk nesting |
| `cob-faceidx` | H-004 COB vertex index past the vertex array |
| `cob-poly`    | H-005 COB face with more than 16 vertices |
| `jaw-faceidx` | H-007 JAW triangle index past the vertex array |
| `pcx-dim`     | H-008 PCX window underflow, short buffer the decode overruns |

Run them all (a stack of 8 MiB is enough for `3ds-recurse`):

    ulimit -s 8192
    export ASAN_OPTIONS=detect_leaks=0:abort_on_error=0 UBSAN_OPTIONS=print_stacktrace=0
    for m in 3ds-faceidx 3ds-recurse cob-faceidx cob-poly jaw-faceidx pcx-dim; do
      echo "== $m =="; ./loaders_h "$m" "$(mktemp -d)"
    done

## Expected output

- Fixed code (at 9abddfa and later): every mode prints `survived` and exits 0 with no
  sanitizer report.
- Unfixed code (at 4a2b47c): the sanitizer fires instead, see `HARDEN/loaders.md` for
  the per-mode report line.

The modes run in well under a second each; `3ds-recurse` writes a ~1.8 MB file. The
harness feeds files, not the network, and needs no fixtures beyond what it writes.
