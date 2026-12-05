# Security policy

## Reporting a vulnerability

Please report a suspected vulnerability privately, not in a public issue or pull
request. Use GitHub's private vulnerability reporting for this repository: open the
Security tab and choose "Report a vulnerability". That channel is private to the
maintainers until an advisory is published.

A useful report names the affected file and version, describes the input or conditions
that trigger the problem, and gives the smallest sample that reproduces it. A crafted
asset file (3DS, COB, JAW, OBJ, or PCX) can be attached or described byte by byte.

Please leave personal contact details out of the report unless you want to be credited.
A reproduction and a description are enough.

## Scope

Plush is a software rendering library. Its main untrusted input is the asset files it
parses. Memory-safety problems in the loaders (`read_3ds.c`, `read_cob.c`,
`read_jaw.c`, `read_obj.c`, `read_pcx.c`) and in the code that consumes a loaded object
are in scope. The known state of the loader attack surface, with falsifiers, is tracked
in `HARDEN.md`.

A caller that passes attacker-controlled files to the readers should treat a successful
return as "parsed without crashing", not as "validated"; the readers fold out-of-range
indices to a safe default rather than rejecting the file.
