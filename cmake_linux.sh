#!/bin/sh

BUILD_DIR=build/gcc/debug
DIRECTORY="gcc"
BUILDTYPE="debug"
CMAKE_BUILD_TYPE="Debug"
CMAKE_GENERATOR="Sublime Text 2 - Unix Makefiles"
ENFORCE32BIT=ON
DIRSUFFIX=""

if [ "$#" -lt "2" ]; then
  echo "Usage cmake_linux.sh <gcc|clang|clang-libc++> <debug|release|reldeb> [x64]"
  exit 1
fi  

if [ "$#" -ge "1" ]; then 

  if [ "$1" = "gcc" ]; then
    export CXX="g++"
    export CC="gcc"
    DIRECTORY="gcc"
  fi

  if [ "$1" = "clang" ]; then
    export CXX="clang++"
    export CC="clang"   
    DIRECTORY="clang"
    CMAKE_CXX_FLAGS="-stdlib=libstdc++"
  fi 

  if [ "$1" = "clang-libc++" ]; then
    export CXX="clang++"
    export CC="clang"   
    DIRECTORY="clang-libc++"
    CMAKE_CXX_FLAGS="-stdlib=libc++"
  fi  
fi

if [ "$#" -ge "2" ]; then 

  if [ "$2" = "debug" ]; then
    BUILDTYPE="debug"
    CMAKE_BUILD_TYPE="Debug"
  fi

  if [ "$2" = "release" ]; then
    BUILDTYPE="release"
    CMAKE_BUILD_TYPE="Release"
  fi  

  if [ "$2" = "reldeb" ]; then
    BUILDTYPE="relwithdebinfo"
    CMAKE_BUILD_TYPE="relwithdebinfo"
  fi    
fi

if [ "$#" -ge "3" ]; then
  if [ "$3" = "x64" ]; then
    ENFORCE32BIT=OFF
    DIRSUFFIX="64"
  fi
fi

BUILDDIR=build/$DIRECTORY$DIRSUFFIX/$BUILDTYPE

mkdir -p $BUILDDIR
cd $BUILDDIR

cmake -G"$CMAKE_GENERATOR" -DCMAKE_BUILD_TYPE=$CMAKE_BUILD_TYPE -DCMAKE_CXX_FLAGS="$CMAKE_CXX_FLAGS" -DID_ENFORCE32BIT="$ENFORCE32BIT" ../../..
