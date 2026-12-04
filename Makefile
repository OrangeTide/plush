# Makefile for the Plush 3D library.
#
# Portable: written for POSIX make and works unmodified with GNU make and
# BSD make. Override any variable on the command line, for example:
#
#   make CC=clang CFLAGS="-O2 -g"
#   make PREFIX=/usr/local install
#   make DESTDIR=/tmp/stage install
#   make test

VERSION = 1.2.0

# Toolchain
CC      = cc
AR      = ar
RANLIB  = ranlib
CFLAGS  = -O2 -Wall
CPPFLAGS =
LDFLAGS =
LDLIBS  = -lm

# Optional wrapper for running the test binary, for example RUNNER=qemu-m68k
# to run a cross-compiled binary under an emulator. Empty means run directly.
RUNNER =

# Installation layout
PREFIX     = /usr/local
LIBDIR     = $(PREFIX)/lib
INCLUDEDIR = $(PREFIX)/include
INSTALL    = install

# Build products
LIB = libplush.a

# Library sources and objects. Keep OBJ in step with SRC.
SRC = cam.c clip.c light.c make.c mat.c math.c obj.c \
      pf_ptex.c pf_solid.c pf_tex.c pf_trans.c plush.c \
      read_3ds.c read_cob.c read_jaw.c read_pcx.c render.c \
      spline.c text.c
OBJ = cam.o clip.o light.o make.o mat.o math.o obj.o \
      pf_ptex.o pf_solid.o pf_tex.o pf_trans.o plush.o \
      read_3ds.o read_cob.o read_jaw.o read_pcx.o render.o \
      spline.o text.o

# Public headers that get installed.
HEADERS = plush.h pl_conf.h pl_defs.h pl_types.h

# Test program
TEST_SRC = tests/smoke.c
TEST_BIN = tests/smoke

.SUFFIXES:
.SUFFIXES: .c .o

all: $(LIB)

$(LIB): $(OBJ)
	$(AR) rc $(LIB) $(OBJ)
	$(RANLIB) $(LIB)

.c.o:
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Build and run the test suite.
test check: $(TEST_BIN)
	$(RUNNER) ./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRC) $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) -I. $(TEST_SRC) -o $(TEST_BIN) \
	    $(LDFLAGS) $(LIB) $(LDLIBS)

# Install the static library and public headers under PREFIX.
install: $(LIB)
	$(INSTALL) -d $(DESTDIR)$(LIBDIR)
	$(INSTALL) -m 644 $(LIB) $(DESTDIR)$(LIBDIR)/$(LIB)
	$(INSTALL) -d $(DESTDIR)$(INCLUDEDIR)
	for h in $(HEADERS); do \
	    $(INSTALL) -m 644 $$h $(DESTDIR)$(INCLUDEDIR)/$$h; \
	done

uninstall:
	rm -f $(DESTDIR)$(LIBDIR)/$(LIB)
	for h in $(HEADERS); do \
	    rm -f $(DESTDIR)$(INCLUDEDIR)/$$h; \
	done

clean:
	rm -f $(OBJ) $(LIB) $(TEST_BIN)

.PHONY: all test check install uninstall clean
