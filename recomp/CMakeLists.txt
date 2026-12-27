add_library(ppcrecomp_core STATIC
    src/dol.cpp
    src/disc.cpp
    src/analysis.cpp
    src/effects.cpp
    src/emit_c.cpp
    src/locals.cpp
    src/modules.cpp
)
target_include_directories(ppcrecomp_core PUBLIC src)
target_link_libraries(ppcrecomp_core PUBLIC ppc)

# The recompiler's version: a digest of what decides its output. Each translation keeps it (recompiler.txt), and a game
# translated by another version does not build (runtime/CMakeLists.txt).
file(GLOB version_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*)
list(APPEND version_sources ${CMAKE_SOURCE_DIR}/ppc/ppc_runtime.h)
write_version(recompiler.txt ${version_sources})
set_source_files_properties(src/emit_c.cpp PROPERTIES COMPILE_DEFINITIONS RECOMPILER_VERSION="${version}")

find_package(zstd CONFIG REQUIRED)  # RVZ disc images
target_link_libraries(ppcrecomp_core PRIVATE zstd::libzstd)

add_executable(ppcrecomp src/main.cpp)
target_link_libraries(ppcrecomp PRIVATE ppcrecomp_core)
