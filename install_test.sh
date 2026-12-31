#!/usr/bin/env sh
# Installs pcre2cpp into ./dist and builds the tests against the installed package.
# Every argument is passed to configuration of both projects, e.g. ./install_test.sh -DPCRE2CPP_BUILD_MODULES=ON
set -e
rm -rf build/install-lib build/install-test dist
cmake -S . -B build/install-lib -G Ninja -DCMAKE_BUILD_TYPE=Release -DPCRE2CPP_BUILD_TESTS=OFF -DPCRE2CPP_BUILD_EXAMPLES=OFF -DPCRE2CPP_INSTALL=ON "$@"
cmake --build build/install-lib
cmake --install build/install-lib --prefix dist
cmake -S . -B build/install-test -G Ninja -DCMAKE_BUILD_TYPE=Release -DPCRE2CPP_INSTALL_TEST=ON -DPCRE2CPP_INSTALL=OFF \
	-DCMAKE_PREFIX_PATH="$(pwd)/dist" "$@"
cmake --build build/install-test
ctest --test-dir build/install-test --output-on-failure
