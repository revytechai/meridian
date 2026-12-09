# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
#
# Meridian -- UEFI boot manager. Root entry point for the work that can be
# done on a build host: the Conn text-menu engine in conn/ builds and tests as
# an ordinary host program. This fork follows upstream's build for the firmware
# image itself (an EDK2 build, see INSTALL.md); nothing here changes it.

REPO_PURPOSE = fork

# The Conn engine's Makefile is GNU make syntax, so the wrappers below call
# GNU make by name. Override on a host where GNU make is called "make":
#   make test GMAKE=make
GMAKE ?= gmake
CONN  ?= conn
JSON  ?= 0
# What the host build needs, checked by preflight. Override any of them on a
# host that keeps them elsewhere (CC=clang, EDK2=/path/to/edk2, MAGICK=...).
# The Conn build is handed the EDK2 that preflight checked, as an absolute path.
CC    ?= cc
EDK2  ?= $(CONN)/../edk2
MAGICK ?= magick

.PHONY: help purpose preflight preflight-render test render-themes clean

help:
	@echo "purpose: $(REPO_PURPOSE)"
	@echo "Meridian: UEFI boot manager; conn/ is its text-menu engine."
	@echo "targets:"
	@echo "  preflight     check the tools and submodules the host build needs (JSON=1 for JSON)"
	@echo "  test          build and run the Conn host suite (unit tests + golden render)"
	@echo "  render-themes render every Conn theme to .github/media/"
	@echo "  clean         remove the Conn host build directory"
	@echo "variables: GMAKE CONN CC EDK2 MAGICK JSON (preflight-render checks MAGICK, as render-themes needs it)"
	@echo "the firmware image is an EDK2 build: see INSTALL.md"

purpose:
	@echo "$(REPO_PURPOSE)"

preflight:
	@ok=1; \
	set -- $(GMAKE); command -v "$$1" >/dev/null 2>&1 || { echo "preflight: $(GMAKE) not found; install GNU make or run 'make GMAKE=make'" >&2; ok=0; }; \
	set -- $(CC); command -v "$$1" >/dev/null 2>&1 || { echo "preflight: CC=$(CC) not found; install a C compiler or set CC=" >&2; ok=0; }; \
	test -f $(CONN)/Makefile || { echo "preflight: $(CONN)/Makefile not found (check that CONN=$(CONN) is the Conn engine directory)" >&2; ok=0; }; \
	test -f $(CONN)/../libstatemachines/src/state_machine.c || { echo "preflight: the libstatemachines submodule is empty; initialise the submodule" >&2; ok=0; }; \
	test -f $(EDK2)/MdePkg/Include/Uefi.h || { echo "preflight: the edk2 submodule is empty ($(EDK2)); initialise the submodule" >&2; ok=0; }; \
	if [ "$(JSON)" = 1 ] || [ "$(JSON)" = true ]; then \
		if [ $$ok = 1 ]; then echo '{"purpose": "$(REPO_PURPOSE)", "ok": true}'; \
		else echo '{"purpose": "$(REPO_PURPOSE)", "ok": false}'; exit 1; fi; \
	else \
		if [ $$ok = 1 ]; then echo "preflight: ok"; else exit 1; fi; \
	fi

# render-themes alone needs ImageMagick, to shrink the screenshots.
preflight-render:
	@set -- $(MAGICK); command -v "$$1" >/dev/null 2>&1 || { echo "preflight: MAGICK=$(MAGICK) not found; render-themes needs ImageMagick" >&2; exit 1; }

test: preflight
	$(GMAKE) -C $(CONN) test EDK2=$$(cd $(EDK2) && pwd)
	MAKE_PROG='$(MAKE)' sh $(CONN)/test/root_makefile_test.sh

render-themes: preflight preflight-render
	$(GMAKE) -C $(CONN) render-themes EDK2=$$(cd $(EDK2) && pwd)

clean:
	$(GMAKE) -C $(CONN) clean
