#!/bin/sh
set -e
.buildtools/cmake/data/bin/cmake --build build --target Check -j 4
build/Check "$@"
