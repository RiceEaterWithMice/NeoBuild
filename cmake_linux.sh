#!/bin/sh
set -eu

usage()
{
    echo "Usage: $0 <gcc|clang|clang-libc++> <debug|release|reldeb>" >&2
    exit 2
}

[ "$#" -eq 2 ] || usage

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
COMPILER=$1
CONFIG=$2
CXX_FLAGS=

case "$COMPILER" in
    gcc)
        CC=gcc
        CXX=g++
        ;;
    clang)
        CC=clang
        CXX=clang++
        CXX_FLAGS="-stdlib=libstdc++"
        ;;
    clang-libc++)
        CC=clang
        CXX=clang++
        CXX_FLAGS="-stdlib=libc++"
        ;;
    *)
        usage
        ;;
esac

case "$CONFIG" in
    debug)
        BUILD_CONFIG=debug
        CMAKE_BUILD_TYPE=Debug
        ;;
    release)
        BUILD_CONFIG=release
        CMAKE_BUILD_TYPE=Release
        ;;
    reldeb)
        BUILD_CONFIG=relwithdebinfo
        CMAKE_BUILD_TYPE=RelWithDebInfo
        ;;
    *)
        usage
        ;;
esac

BUILD_DIR="$SCRIPT_DIR/build/$COMPILER/$BUILD_CONFIG"
mkdir -p "$BUILD_DIR"

export CC
export CXX

cmake -S "$SCRIPT_DIR/src" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE="$CMAKE_BUILD_TYPE" \
    -DCMAKE_CXX_FLAGS="$CXX_FLAGS" \
    -DFORCE_COLOR_OUTPUT=ON \
    -DBUILD_TESTING=ON
