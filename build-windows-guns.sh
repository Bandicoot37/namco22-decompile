#!/bin/bash
# Windows x64 build of Time Crisis, Time Crisis II and Crisis Zone only (from Linux or WSL).
#   ./build-windows-guns.sh /path/to/folder-with-the-rom-zips
# The folder holds timecris.zip, timecrs2.zip, crszone.zip (split sets: also namco_tssio.zip, namco_csz1.zip).
# Result: windows-guns/  (the three .exe and roms/ left empty: copy your zips there). JOBS=n limits parallel compiles.
set -e
cd "$(dirname "$0")"
TOP="$PWD"
R=$(realpath -- "${1:?usage: ./build-windows-guns.sh ROM_FOLDER}")
export JOBS="${JOBS:-2}"
zips() { for z in "$@"; do [ -f "$R/$z" ] && printf '%s\n' "$R/$z"; done; true; }
unpack() { local dir=$1; shift; local list; mapfile -t list < <(zips "$@")
           [ ${#list[@]} -gt 0 ] || { echo "$1 not found in $R"; exit 1; }
           ( cd "$dir" && python3 tools/setup_roms.py "${list[@]}" ); }

unpack tc2      timecrs2.zip namco_tssio.zip
unpack crszone  crszone.zip  namco_csz1.zip
unpack timecris timecris.zip

bash tc2/build-windows.sh          # also downloads SDL2 and zlib, and writes the MinGW toolchain file used below
bash crszone/build-windows.sh
cmake -S timecris -B build-win/tc -DCMAKE_TOOLCHAIN_FILE="$TOP/tc2/build-win/toolchain.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build-win/tc --target tc -j"$JOBS"

OUT="$TOP/windows-guns"
rm -rf "$OUT"; mkdir -p "$OUT/roms"
cp tc2/windows-release/TimeCrisis2.exe crszone/windows-release/CrisisZone.exe "$OUT/"
cp build-win/tc/tc.exe "$OUT/TimeCrisis.exe"
x86_64-w64-mingw32-strip "$OUT/TimeCrisis.exe"
mkdir -p "$OUT/hotr" && cp tc2/packaging/hotr/* "$OUT/hotr/"
echo "Done: $OUT"
