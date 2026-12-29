#!/usr/bin/env bash
# mayhem/build.sh — builds cpi's fuzz harnesses (sanitized project code), their -standalone
# reproducers, and the real `cpi` binary (normal flags) that mayhem/test.sh runs.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
QT_CFLAGS=$(pkg-config --cflags Qt6Core)
QT_LIBS=$(pkg-config --libs Qt6Core)
MOC=$(ls /usr/lib/qt6/libexec/moc /usr/lib/*/qt6/libexec/moc 2>/dev/null | head -1 || true)
[ -x "$MOC" ] || { echo "moc not found" >&2; exit 1; }

# *.o is gitignored upstream, so a `git clean -ffdX` removes every object
W="$SRC/mayhem/obj"
mkdir -p "$W"
"$MOC" ptyprocess.h -o "$W/moc_ptyprocess.cpp"

fz() { $CXX -std=c++20 -fPIC -fsanitize=fuzzer-no-link $QT_CFLAGS -I"$SRC" $SANITIZER_FLAGS $DEBUG_FLAGS -c "$1" -o "$2"; }
fz global.cpp "$W/global.o"
fz print.cpp "$W/print.o"
fz ptyprocess.cpp "$W/ptyprocess.o"
fz "$W/moc_ptyprocess.cpp" "$W/moc_ptyprocess.o"
fz codegenerator.cpp "$W/codegenerator.o"
fz compiler.cpp "$W/compiler.o"
fz mayhem/fuzz_globals.cpp "$W/fuzz_globals.o"
fz mayhem/fuzz_codegen.cpp "$W/fuzz_codegen.o"
fz mayhem/fuzz_compile_file.cpp "$W/fuzz_compile_file.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$W/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$W/standalone_main.o"

COMMON="$W/global.o $W/print.o $W/ptyprocess.o $W/moc_ptyprocess.o $W/fuzz_globals.o $W/lsan_off.o"
link() {  # name objs...
  local name=$1; shift
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$@" $COMMON $QT_LIBS -o "/mayhem/$name"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link "$W/standalone_main.o" "$@" $COMMON $QT_LIBS -o "/mayhem/$name-standalone"
}
link fuzz_codegen "$W/fuzz_codegen.o" "$W/codegenerator.o" "$W/compiler.o"
link fuzz_compile_file "$W/fuzz_compile_file.o"

# The real cpi binary with the project's NORMAL flags, for mayhem/test.sh.
T="$SRC/mayhem/obj-test"
mkdir -p "$T"
"$MOC" ptyprocess.h -o "$T/moc_ptyprocess.cpp"
for f in main compiler codegenerator global print ptyprocess; do
  $CXX -std=c++20 -O1 -fPIC $QT_CFLAGS -I"$SRC" $COVERAGE_FLAGS -c $f.cpp -o "$T/$f.o"
done
$CXX -std=c++20 -O1 -fPIC $QT_CFLAGS -I"$SRC" $COVERAGE_FLAGS -c "$T/moc_ptyprocess.cpp" -o "$T/moc_ptyprocess.o"
$CXX $COVERAGE_FLAGS "$T"/*.o $QT_LIBS -o "$SRC/cpi"
