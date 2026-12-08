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

.PHONY: help purpose preflight test render-themes clean

help:
	@echo "purpose: $(REPO_PURPOSE)"
	@echo "Meridian: UEFI boot manager; conn/ is its text-menu engine."
	@echo "targets:"
	@echo "  preflight     check the tools and sources the host build needs (JSON=1 for JSON)"
	@echo "  test          build and run the Conn host suite (unit tests + golden render)"
	@echo "  render-themes render every Conn theme to .github/media/"
	@echo "  clean         remove the Conn host build directory"
	@echo "the firmware image is an EDK2 build: see INSTALL.md"

purpose:
	@echo "$(REPO_PURPOSE)"

preflight:
	@ok=1; \
	set -- $(GMAKE); command -v "$$1" >/dev/null 2>&1 || { echo "preflight: $(GMAKE) not found; install GNU make or run 'make GMAKE=make'" >&2; ok=0; }; \
	command -v cc >/dev/null 2>&1 || { echo "preflight: cc not found" >&2; ok=0; }; \
	test -f $(CONN)/Makefile || { echo "preflight: $(CONN)/Makefile not found (check that CONN=$(CONN) is the Conn engine directory)" >&2; ok=0; }; \
	if [ "$(JSON)" = 1 ] || [ "$(JSON)" = true ]; then \
		if [ $$ok = 1 ]; then echo '{"purpose": "$(REPO_PURPOSE)", "ok": true}'; \
		else echo '{"purpose": "$(REPO_PURPOSE)", "ok": false}'; exit 1; fi; \
	else \
		if [ $$ok = 1 ]; then echo "preflight: ok"; else exit 1; fi; \
	fi

test: preflight
	$(GMAKE) -C $(CONN) test

render-themes: preflight
	$(GMAKE) -C $(CONN) render-themes

clean:
	$(GMAKE) -C $(CONN) clean
