@echo off
:: Installs pcre2cpp into .\dist and builds the tests against the installed package (run from VS Developer Command Prompt)
:: Every argument is passed to configuration of both projects, e.g. install_test.bat -DPCRE2CPP_BUILD_MODULES=ON
if exist build\install-lib rmdir /s /q build\install-lib
if exist build\install-test rmdir /s /q build\install-test
if exist dist rmdir /s /q dist
cmake -S . -B build/install-lib -G Ninja -DCMAKE_BUILD_TYPE=Release -DPCRE2CPP_BUILD_TESTS=OFF -DPCRE2CPP_BUILD_EXAMPLES=OFF -DPCRE2CPP_INSTALL=ON %* || exit /b 1
cmake --build build/install-lib || exit /b 1
cmake --install build/install-lib --prefix dist || exit /b 1
cmake -S . -B build/install-test -G Ninja -DCMAKE_BUILD_TYPE=Release -DPCRE2CPP_INSTALL_TEST=ON -DPCRE2CPP_INSTALL=OFF -DCMAKE_PREFIX_PATH="%cd%/dist" %* || exit /b 1
cmake --build build/install-test || exit /b 1
ctest --test-dir build/install-test --output-on-failure
