@echo off
rem Build edit_distance.dll with MinGW gcc (run from project root)
if not exist build mkdir build
gcc -std=c11 -O2 -Iinclude -Isrc -shared -DED_BUILD_DLL -static-libgcc src\ed_common.c src\ed_dp.c src\ed_bitpar.c -o build\edit_distance.dll
if errorlevel 1 (
  echo Build failed. Check that gcc is in PATH.
  exit /b 1
)
echo Done: build\edit_distance.dll
