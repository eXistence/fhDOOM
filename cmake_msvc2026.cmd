set QTDIR=C:\dev\Qt\x86\5.15.2\msvc2019
mkdir build\msvc2026-x86
pushd build\msvc2026-x86
cmake -G "Visual Studio 18 2026" -A Win32 %* ../..
popd