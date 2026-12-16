SHELL := /bin/bash
ROOT := $(CURDIR)
OUT ?= $(ROOT)/build-output/alpha
BITCOIN ?= $(OUT)/bitcoin
FRONTEND ?= $(OUT)/frontend
FIXTURE ?= $(OUT)/fixture
.PHONY: all bitcoin corepi test image fixture reproduce release
all: test image

bitcoin: $(BITCOIN)/.built
$(BITCOIN)/.built: build/bitcoin-core.sh build/toolchain.sh build/setting.py config/versions.toml
	mkdir -p "$(OUT)"
	mkdir "$(BITCOIN)"
	cd "$(BITCOIN)" && bash "$(ROOT)/build/bitcoin-core.sh"
	touch "$@"

corepi: $(FRONTEND)/.built
$(FRONTEND)/.built: build/corepi.sh build/compile.sh build/toolchain.sh build/setting.py config/versions.toml config/runtime.sha256 $(wildcard src/*/* src/*.c)
	mkdir -p "$(OUT)"
	mkdir "$(FRONTEND)"
	cd "$(FRONTEND)" && bash "$(ROOT)/build/corepi.sh"
	touch "$@"

test:
	python3 -m unittest discover -s tests
	mkdir -p "$(OUT)/tests"
	set -e; for i in cp09 cp10; do \
	  $(CC) -std=c11 -Wall -Wextra -Werror tests/$${i}_ui.c -o "$(OUT)/tests/$$i"; \
	  "$(OUT)/tests/$$i"; \
	done
