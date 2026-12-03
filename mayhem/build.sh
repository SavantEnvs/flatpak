#!/usr/bin/env bash
# mayhem/build.sh — build flatpak (sanitized, static libflatpak-common) + the libFuzzer harnesses in
# mayhem/harnesses/, and a normal-flags build of upstream's GLib unit tests for mayhem/test.sh.
# Re-runnable and offline: the meson wrap-git subprojects come from /opt/toolchains/deps (Dockerfile).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${FLATPAK_LIBGLNX_SRC:=/opt/toolchains/deps/libglnx-2ed30d8a697edb914664ef53e0406fc651a4a611/src}"
: "${FLATPAK_VSC_SRC:=/opt/toolchains/deps/variant-schema-compiler-4c18b9ef404bb97ba4cfd1312f9de7cffea62334/src}"
export CC CXX
cd "$SRC"

# 0) Offline meson subprojects (subprojects/libglnx and subprojects/variant-schema-compiler are
#    gitignored upstream; recreate them from the in-image pinned copies).
if [ ! -f subprojects/libglnx/meson.build ]; then
  rm -rf subprojects/libglnx; cp -r "$FLATPAK_LIBGLNX_SRC" subprojects/libglnx; chmod -R u+w subprojects/libglnx
fi
if [ ! -f subprojects/variant-schema-compiler/meson.build ]; then
  rm -rf subprojects/variant-schema-compiler
  cp -r "$FLATPAK_VSC_SRC" subprojects/variant-schema-compiler; chmod -R u+w subprojects/variant-schema-compiler
  cp subprojects/packagefiles/variant-schema-compiler/meson.build subprojects/variant-schema-compiler/
fi

COMMON_OPTS=(--wrap-mode=nodownload -Ddefault_library=static -Dsystem_helper=disabled -Dman=disabled
  -Ddocbook_docs=disabled -Dgir=disabled -Dapi_docs=disabled -Dmalcontent=disabled -Dsystemd=disabled
  -Ddconf=disabled -Dselinux_module=disabled -Dwayland_security_context=disabled
  -Dsystem_bubblewrap=bwrap -Dsystem_dbus_proxy=xdg-dbus-proxy)

msetup() { # <builddir> <args...>
  local b="$1"; shift
  if [ -f "$b/build.ninja" ]; then meson setup --reconfigure "$b" "$@"; else meson setup "$b" "$@"; fi
}

# 1) Sanitized + coverage-instrumented build of the project (the fuzzed code is instrumented).
# SanCov (fuzzer-no-link) on the library objects, so libFuzzer/Mayhem see edges in flatpak's code.
: "${FUZZ_COV_FLAGS=-fsanitize=fuzzer-no-link}"
B=mayhem/build-fuzz
CFLAGS="$SANITIZER_FLAGS $FUZZ_COV_FLAGS $DEBUG_FLAGS -O1" LDFLAGS="$SANITIZER_FLAGS" \
  msetup "$B" "${COMMON_OPTS[@]}" -Dtests=false -Dinstalled_tests=false
ninja -C "$B" -j"$MAYHEM_JOBS" common/libflatpak-common.a common/libflatpak-common-base.a subprojects/libglnx/libglnx.a

# 2) Harnesses: libFuzzer binary + standalone reproducer each.
PKGS="glib-2.0 gio-2.0 gio-unix-2.0 ostree-1 json-glib-1.0 libarchive libcurl libxml-2.0 libzstd appstream gdk-pixbuf-2.0 libseccomp gpgme xau libcap fuse3"
INC="-I. -Icommon -I$B -I$B/common -Isubprojects/libglnx -I$B/subprojects/libglnx -include config.h -DFLATPAK_COMPILATION=1"
LIBS="-Wl,--start-group $B/common/libflatpak-common.a $B/common/libflatpak-common-base.a $B/subprojects/libglnx/libglnx.a -Wl,--end-group $(pkg-config --libs $PKGS) -lgpg-error"
CFL="$SANITIZER_FLAGS $FUZZ_COV_FLAGS $DEBUG_FLAGS -O1 $(pkg-config --cflags $PKGS) $INC"
mkdir -p mayhem/out
$CC $CFL -c mayhem/lsan_off.c -o mayhem/out/lsan_off.o
$CC $CFL -c "$STANDALONE_FUZZ_MAIN" -o mayhem/out/standalone_main.o
for h in mayhem/harnesses/*.c; do
  n=$(basename "$h" .c)
  $CC $CFL -c "$h" -o mayhem/out/$n.o
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE mayhem/out/$n.o mayhem/out/lsan_off.o $LIBS -o "/mayhem/$n"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS mayhem/out/standalone_main.o mayhem/out/$n.o mayhem/out/lsan_off.o $LIBS -o "/mayhem/$n-standalone"
done

# 3) Upstream's GLib unit tests, NORMAL flags (independent build), run by mayhem/test.sh.
T=mayhem/build-tests
(unset CFLAGS LDFLAGS; CFLAGS="$COVERAGE_FLAGS" LDFLAGS="$COVERAGE_FLAGS" \
  msetup "$T" "${COMMON_OPTS[@]}" -Dtests=true -Dinstalled_tests=false)
ninja -C "$T" -j"$MAYHEM_JOBS" tests/testcommon tests/test-context tests/test-ref-utils tests/test-locale-utils tests/test-dbus-utils
