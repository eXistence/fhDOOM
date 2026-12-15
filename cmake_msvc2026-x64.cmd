#set QTDIR=C:\dev\Qt\6.10.0\msvc2022_64
mkdir build\msvc2026-x64
pushd build\msvc2026-x64
cmake -G "Visual Studio 18 2026" %* ../..
popd