# The port of TCC.EXE: build/replay, the harness that checks translated functions against
# calls recorded in Borland's TCC.EXE (README.md).  Carried from bc20/port's Makefile; the
# native build and the library come with stage 10's later steps.
CC ?= cc
CFLAGS ?= -std=c11 -O2 -g -fPIC -Wall -Wextra -Wno-missing-field-initializers \
          -Werror=implicit-function-declaration
# _DEFAULT_SOURCE: glibc declares POSIX functions (fork, opendir ...) under -std=c11 only then
CPPFLAGS += -Iinclude -Ireplay -D_DEFAULT_SOURCE

SRC := $(sort $(wildcard src/*/*.c))
REPLAY := replay/replay.c replay/functions.c
OBJ := $(patsubst %.c,build/obj/%.o,$(SRC) $(REPLAY)) build/obj/adapters.o

build/replay: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# the generated adapters (tools/genadapters.py): committed, since making them needs TCC.EXE
# (for its code addresses); remade when the toolchain is installed for ../tcc
ADAPTERS := generated/adapters.c
ifneq ($(wildcard ../tcc/toolchain/TC101/BIN/TCC.EXE),)
$(ADAPTERS): tools/genadapters.py tools/record.py $(SRC)
	python3 tools/genadapters.py adapters $@
endif

build/obj/adapters.o: $(ADAPTERS) $(wildcard include/*.h replay/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

build/obj/%.o: %.c $(wildcard include/*.h replay/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

# replay every translated function against its records (tools/record.py makes them)
.PHONY: check
check: build/replay
	@sh tools/check.sh

.PHONY: clean
clean:
	rm -rf build
