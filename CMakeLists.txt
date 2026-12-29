cmake_minimum_required(VERSION 3.16)
# Names the project and declares it only uses C
project(TheBookmakersApprentice C)

# Located the pkg-config tool, which reports the compiler and linker flags needed to use the installed libraries. REQUIRED means configuration failed if not found.
find_package(PkgConfig REQUIRED)
#  Finds the libraries and requires them, and targets into a single target called PKG:DEPENDENCY_REQUIRED
pkg_check_modules(DEPENDENCIES_REQUIRED REQUIRED IMPORTED_TARGET sdl3 sdl3-ttf libcjson)

# Builds a program called game from the source files
add_executable(game src/main.c src/editbox.c src/json_wordbank.c src/equivalentbox.c)
# -Wall enables common warnings, -Werror turns warnings into errors, -pedantic warns about code that goes against ISO C
target_compile_options(game PRIVATE -Wall -Werror -pedantic)
# Links game against the libraries
target_link_libraries(game PRIVATE PkgConfig::DEPENDENCIES_REQUIRED)

# Checks for leaks and memory errors
target_compile_options(game PRIVATE -g -fsanitize=address)
target_link_options(game PRIVATE -fsanitize=address)
