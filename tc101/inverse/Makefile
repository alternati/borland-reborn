# make check: every probe in tests/ against libtcc101 (TCC101_LIB), and the stages (stages/README.md)
# make dictionary: the inverse dictionary in build/dict.sqlite (docs/DICTIONARY.md)
# make dictcheck: a small dictionary, its round trip and the cover of tests/dict/known.c
# make deccheck: the decompiler on the hand-written functions of tests/decompile, and planted faults
PYTHON ?= python3
# the dictionary's tools and the decompiler need iced-x86
DICTPY ?= ../../.venv/bin/python3
DICTARGS ?= --limit 220000 --optset bumpyz,uw2

check:
	$(PYTHON) tools/rulecheck.py
	$(PYTHON) stages/statecheck.py
	$(PYTHON) stages/undotest.py
	$(PYTHON) stages/decomptest.py
	$(PYTHON) stages/filetest.py

dictionary:
	$(DICTPY) tools/gendict.py $(DICTARGS)

dictcheck:
	$(DICTPY) tools/dictcheck.py

deccheck:
	$(DICTPY) tools/deccheck.py

.PHONY: check dictionary dictcheck deccheck
