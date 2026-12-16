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

# Local only. A pre-existing disposable fixture can be selected explicitly.
fixture:
	@if [[ "$(FIXTURE)" == "$(OUT)/fixture" && ! -e "$(FIXTURE)" ]]; then \
	  mkdir -p "$(FIXTURE)" && cd "$(FIXTURE)" && bash "$(ROOT)/build/fixture.sh" || exit 1; \
	fi
	@test -f "$(FIXTURE)/policy.json" && test -f "$(FIXTURE)/Card-B/input.psbt" && test -f "$(FIXTURE)/Card-B/wallet.dat"

# Use a fresh OUT per build. The packager never overwrites an existing image.
image: bitcoin corepi fixture
	mkdir "$(OUT)/image"
	cd "$(OUT)/image" && bash "$(ROOT)/build/package.sh" "$(BITCOIN)" "$(FRONTEND)/programs" "$(FIXTURE)" "$(CACHE)"

# The CI matrices supply physical binaries in two separate directories.
# Locally, build both sets from scratch unless both paths were supplied.
reproduce: test fixture
	@set -eu; if [[ -n "$(PROGRAMS_A)$(PROGRAMS_B)" ]]; then \
	  test -d "$(PROGRAMS_A)" && test -d "$(PROGRAMS_B)" && ! [[ "$(PROGRAMS_A)" -ef "$(PROGRAMS_B)" ]] || exit 1; \
	fi; for i in a b; do \
	  case $$i in a) programs="$(PROGRAMS_A)";; b) programs="$(PROGRAMS_B)";; esac; \
	  base="$(OUT)/$$i"; mkdir -p "$$base"; \
	  if [[ -z "$$programs" ]]; then \
	    $(MAKE) OUT="$$base" BITCOIN="$$base/bitcoin" FRONTEND="$$base/frontend" bitcoin corepi; \
	    core="$$base/bitcoin"; init="$$base/frontend/programs"; \
	  else core="$$programs"; init="$$programs"; fi; \
	  mkdir "$$base/image"; \
	  (cd "$$base/image" && bash "$(ROOT)/build/package.sh" "$$core" "$$init" "$(FIXTURE)" "$(CACHE)"); \
	done
	cmp "$(OUT)/a/image/corepi-cp10.img" "$(OUT)/b/image/corepi-cp10.img"

.PHONY: candidate
ifeq ($(filter release,$(MAKECMDGOALS)),release)
.PHONY: check-tag
check-tag:
	cd build && python3 -c 'import candidate; candidate.revision(True)'
test fixture: check-tag
endif

candidate release: reproduce
	python3 build/candidate.py "$(OUT)/a/image/corepi-cp10.img" "$(OUT)/b/image/corepi-cp10.img" \
	  "$(FIXTURE)" "$(OUT)/$@" $(if $(filter release,$@),--tagged)
	cd "$(OUT)/$@" && shasum -a 256 -c SHA256SUMS
