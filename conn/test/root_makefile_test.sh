#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
#
# The root Makefile's preflight: it passes on a host that has what the Conn
# build needs, and each missing piece (the C compiler, the two submodules, and
# ImageMagick for render-themes) fails it with a message that names the piece.
# Run from the repository root: sh conn/test/root_makefile_test.sh

set -u
# Run from `make test`, this inherits the caller's make flags and JSON=1: the
# cases below must see a plain make (and the default Conn directory). The
# caller's CC, EDK2, MAGICK and GMAKE stay:
# they say where this host keeps its tools. MAKE_PROG is the make that started us.
unset MAKEFLAGS MAKELEVEL MFLAGS JSON CONN
MAKE_PROG=${MAKE_PROG:-make}
fails=0
NO_SUCH=/nonexistent-for-preflight-test

expect_fail() {
    name=$1
    needle=$2
    shift 2
    out=$("$MAKE_PROG" "$@" 2>&1)
    status=$?
    if [ "$status" -eq 0 ]; then
        echo "  FAIL: $name: the preflight passed"
        fails=$((fails + 1))
    elif ! printf '%s' "$out" | grep -q "$needle"; then
        echo "  FAIL: $name: the message does not name $needle: $out"
        fails=$((fails + 1))
    fi
}

base=$("$MAKE_PROG" preflight 2>&1)
if [ "$base" != "preflight: ok" ]; then
    echo "  FAIL: preflight does not pass on this host, so the failure cases mean nothing: $base"
    fails=$((fails + 1))
fi
if ! "$MAKE_PROG" help | grep -q "EDK2"; then
    echo "  FAIL: make help does not list the variables"
    fails=$((fails + 1))
fi

# The libstatemachines check follows the Conn directory: point CONN at a copy
# that has a Makefile and no sibling submodule.
scratch=$(mktemp -d "${TMPDIR:-/tmp}/preflight-test.XXXXXX") || { echo "FAIL  root_makefile_test: no scratch directory"; exit 1; }
trap 'rm -rf "$scratch"' EXIT
mkdir "$scratch/conn"
touch "$scratch/conn/Makefile"

expect_fail "no C compiler" "preflight: CC=$NO_SUCH not found" preflight CC=$NO_SUCH
expect_fail "no edk2 submodule" "preflight: the edk2 submodule is empty" preflight EDK2=$NO_SUCH
expect_fail "no libstatemachines submodule" "preflight: the libstatemachines submodule is empty" \
    preflight CONN="$scratch/conn" EDK2="${EDK2:-$PWD/edk2}"
expect_fail "no ImageMagick for render-themes" "preflight: MAGICK=$NO_SUCH not found" preflight-render MAGICK=$NO_SUCH
expect_fail "JSON failure is still JSON" '"ok": false' preflight CC=$NO_SUCH JSON=1
# render-themes stops at the ImageMagick check before it builds anything, and
# the Conn build is handed the EDK2 that preflight checked.
expect_fail "render-themes without ImageMagick" "preflight: MAGICK=$NO_SUCH not found" render-themes MAGICK=$NO_SUCH
if ! "$MAKE_PROG" preflight-render MAGICK=sh >/dev/null 2>&1; then
    echo "  FAIL: preflight-render fails although MAGICK=sh exists"
    fails=$((fails + 1))
fi
# (A dry run of test would run its own recipe line again, so read the Makefile.)
for target in test render-themes; do
    if ! grep -A3 "^$target:" Makefile | grep -q 'EDK2=\$\$(cd'; then
        echo "  FAIL: $target does not hand the Conn build the checked EDK2"
        fails=$((fails + 1))
    fi
done
if command -v magick >/dev/null 2>&1 && ! "$MAKE_PROG" preflight-render >/dev/null 2>&1; then
    echo "  FAIL: preflight-render fails although magick is installed"
    fails=$((fails + 1))
fi

if [ "$fails" -eq 0 ]; then
    echo "PASS  root_makefile_test (preflight names each missing tool and submodule)"
    exit 0
fi
echo "FAIL  root_makefile_test: $fails failure(s)"
exit 1
