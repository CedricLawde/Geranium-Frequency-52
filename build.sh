#!/bin/sh
set -e
export PATH="$PWD/.buildtools/cmake/data/bin:$PATH"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG"
cmake --build build -j 6
