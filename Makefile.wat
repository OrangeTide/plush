# Makefile.wat : DOS/32 build of the Plush 3D library with Open Watcom.
#
# Build it with wmake and the Open Watcom tools (wcc386, wlib, wlink):
#
#   wmake -f Makefile.wat          build plush.lib
#   wmake -f Makefile.wat test     build and run the smoke test
#   wmake -f Makefile.wat clean     remove build products
#
# This targets 32-bit protected-mode DOS (flat memory model) and links the
# test program against the DOS/4G extender. The 16-bit DOS model will not
# build: render.c has a single array larger than 64 KB, which only fits in
# the flat 386 model.
#
# It runs both on a DOS host and on another host cross-building to DOS, for
# example an Open Watcom install on Linux. Running the test (wmake test)
# needs a DOS environment with dos4gw.exe reachable, so on a cross host run
# tests/smoke.exe under a DOS emulator instead.

CC      = wcc386
AR      = wlib
LINK    = wlink

# -bt=dos selects the DOS target. -i=. finds the library's own headers;
# the C run-time headers come from the Watcom INCLUDE setting. -fr sends
# the compiler's diagnostic file to the null device so warnings do not
# litter the tree with .err files (diagnostics still print to the screen).
!ifdef __UNIX__
CFLAGS  = -bt=dos -i=. -fr=/dev/null
!else
CFLAGS  = -bt=dos -i=. -fr=nul
!endif
ARFLAGS = -q -n -b
LINKSYS = system dos4g option stub=wstub.exe

LIB      = plush.lib
TESTEXE  = tests/smoke.exe
TESTOBJ  = tests/smoke.obj

# Object files. Keep OBJS and LIBOBJS in step with each other; LIBOBJS is
# the same list with the + prefix wlib wants.
OBJS = cam.obj clip.obj light.obj make.obj mat.obj math.obj obj.obj &
       pf_ptex.obj pf_solid.obj pf_tex.obj pf_trans.obj plush.obj &
       read_3ds.obj read_cob.obj read_jaw.obj read_obj.obj read_pcx.obj &
       render.obj spline.obj text.obj

LIBOBJS = +cam.obj +clip.obj +light.obj +make.obj +mat.obj +math.obj &
          +obj.obj +pf_ptex.obj +pf_solid.obj +pf_tex.obj +pf_trans.obj &
          +plush.obj +read_3ds.obj +read_cob.obj +read_jaw.obj &
          +read_obj.obj +read_pcx.obj +render.obj +spline.obj +text.obj

.EXTENSIONS:
.EXTENSIONS: .obj .c

all: $(LIB) .SYMBOLIC

$(LIB): $(OBJS)
	$(AR) $(ARFLAGS) $@ $(LIBOBJS)

.c.obj:
	$(CC) $(CFLAGS) $[@ -fo=$^@

# Build and (on a DOS host) run the smoke test.
test: $(TESTEXE) .SYMBOLIC
!ifdef __UNIX__
	@echo Built $(TESTEXE). Run it under a DOS emulator with dos4gw.exe.
!else
	$(TESTEXE)
!endif

$(TESTEXE): tests/smoke.c $(LIB)
	$(CC) $(CFLAGS) tests/smoke.c -fo=$(TESTOBJ)
	$(LINK) $(LINKSYS) name $@ file $(TESTOBJ) library $(LIB)

clean: .SYMBOLIC
!ifdef __UNIX__
	rm -f $(OBJS) $(LIB) $(TESTOBJ) $(TESTEXE) *.err
!else
	del *.obj
	del $(LIB)
	del tests\smoke.obj
	del tests\smoke.exe
	del *.err
!endif
