# The port of TCC.EXE: build/replay, the harness that checks translated functions against
# calls recorded in Borland's TCC.EXE (README.md), and build/tcc, the native build
# (docs/NATIVE.md), and libtcc101, the library (docs/LIBRARY.md).  Carried from bc20/port's
# Makefile.
CC ?= cc
CFLAGS ?= -std=c11 -O2 -g -fPIC -Wall -Wextra -Wno-missing-field-initializers \
          -Werror=implicit-function-declaration
# _DEFAULT_SOURCE: glibc declares POSIX functions (fork, opendir ...) under -std=c11 only then
CPPFLAGS += -Iinclude -Ireplay -D_DEFAULT_SOURCE

SRC := $(sort $(wildcard src/*/*.c))
REPLAY := replay/replay.c replay/functions.c
# native/stack.c's model of TCC.EXE's stack serves the replay too (include/stack.h)
STACK := native/stack.c native/stack_table.c
OBJ := $(patsubst %.c,build/obj/%.o,$(SRC) $(REPLAY) $(STACK)) build/obj/adapters.o

build/replay: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# the generated adapters (tools/genadapters.py): committed, since making them needs TCC.EXE
# (for its code addresses); remade when the toolchain is installed for ../tcc
ADAPTERS := generated/adapters.c
# (and when native/ changes: the stand-ins of the functions it defines are left out of the
# native build)
NATIVE := $(sort $(wildcard native/*.c))
ifneq ($(wildcard ../tcc/toolchain/TC101/BIN/TCC.EXE),)
$(ADAPTERS): tools/genadapters.py tools/record.py $(SRC) $(NATIVE)
	python3 tools/genadapters.py adapters $@
endif

build/obj/adapters.o: $(ADAPTERS) $(wildcard include/*.h replay/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

# (before the general rule) the translations report each call to native/stack.c, as in the
# native build below, so a stack check fires where TCC.EXE's did in the recorded call
build/obj/src/%.o: src/%.c $(wildcard include/*.h replay/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -finstrument-functions -c -o $@ $<

build/obj/native/%.o: native/%.c $(wildcard include/*.h native/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) -Inative $(CFLAGS) -c -o $@ $<

build/obj/%.o: %.c $(wildcard include/*.h replay/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

# the native build (docs/NATIVE.md): the translations with native/ in place of the replay
# harness
NATIVE_OBJ := $(patsubst %.c,build/native/%.o,$(SRC) $(NATIVE)) build/native/adapters.o

build/tcc: $(NATIVE_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

build/native/adapters.o: $(ADAPTERS) $(wildcard include/*.h replay/*.h native/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) -Inative -DPORT_NATIVE $(CFLAGS) -c -o $@ $<

# (before the general rule: make 3.81 takes the first that matches) the translations
# report each call to native/stack.c, which models TCC.EXE's stack
build/native/src/%.o: src/%.c $(wildcard include/*.h replay/*.h native/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) -Inative -DPORT_NATIVE $(CFLAGS) -finstrument-functions -c -o $@ $<

build/native/%.o: %.c $(wildcard include/*.h replay/*.h native/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) -Inative -DPORT_NATIVE $(CFLAGS) -c -o $@ $<

.PHONY: native
native: build/tcc

# the library (include/tcc101.h; docs/LIBRARY.md, stage 10g): the native build's objects,
# native.c without main
LIB_OBJ := $(filter-out build/native/native/native.o,$(NATIVE_OBJ)) build/lib/native.o

build/lib/native.o: native/native.c $(wildcard include/*.h replay/*.h native/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) -Inative -DPORT_NATIVE -DTCC101_LIBRARY $(CFLAGS) -c -o $@ $<

# one relocatable object first, so that the real definitions win over the generated
# stand-ins (weak) inside it: an archive would only pull a member for an undefined name
build/libtcc101.a: $(LIB_OBJ)
	rm -f $@
	$(CC) -r -nostdlib -o build/lib/tcc101.o $^
	ar rcs $@ build/lib/tcc101.o

build/tcc101run: tools/tcc101run.c build/libtcc101.a include/tcc101.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tools/tcc101run.c build/libtcc101.a

# the same as a shared library, for callers in other languages (Exhume's tools/tcc101.py)
# (the compiler's target, not uname: make's shell on Windows answers "windows32")
TARGET := $(shell $(CC) -dumpmachine 2>/dev/null)
SHLIB := build/libtcc101$(if $(findstring darwin,$(TARGET)),.dylib,$(if $(findstring mingw,$(TARGET)),.dll,.so))
$(SHLIB): build/libtcc101.a
	$(CC) -shared -o $@ build/lib/tcc101.o

.PHONY: lib shlib
lib: build/libtcc101.a build/tcc101run
shlib: $(SHLIB)

# compiles without TCC.EXE: build/tcc and libtcc101 must write the same object
.PHONY: smoke
smoke: build/tcc build/tcc101run
	@sh tools/smoke.sh

# replay every translated function against its records (tools/record.py makes them)
.PHONY: check
check: build/replay
	@sh tools/check.sh

.PHONY: clean
clean:
	rm -rf build
