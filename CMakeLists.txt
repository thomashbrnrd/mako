cmake_minimum_required(VERSION 3.25)
project(path_of_radiance_recomp LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)  # games are thousands of small functions: inline them across files

# What runs often in a played scene, so that the compiler favours it: a file from tools/record_profile.py.
set(PPC_PROFILE "" CACHE STRING "Profile to optimise for, or RECORD to build the executable that writes one")
if(PPC_PROFILE STREQUAL "RECORD")
  add_compile_options(-fprofile-instr-generate)
  add_link_options(-fprofile-instr-generate)
elseif(PPC_PROFILE)
  # Code changed since the recording, or never reached by it, is compiled as without a profile.
  add_compile_options(-fprofile-instr-use=${PPC_PROFILE} -Wno-profile-instr-out-of-date -Wno-profile-instr-unprofiled)
  file(SHA256 ${PPC_PROFILE} profile_hash)  # in the commands: a new recording under the same name recompiles everything
  add_compile_definitions(PPC_PROFILE_HASH=${profile_hash})
endif()

# Aurora (MIT, github.com/encounter/aurora): renders the GX stream. Checkout kept outside the repository.
set(AURORA_DIR "" CACHE PATH "Aurora checkout, enables ppcrun_native --render")
if(AURORA_DIR)
  set(AURORA_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
  add_subdirectory(${AURORA_DIR} ${CMAKE_BINARY_DIR}/aurora EXCLUDE_FROM_ALL)
endif()

add_compile_options(-Wall -Wextra)
if(WIN32)
  add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
endif()
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
  add_compile_options(-march=x86-64-v3)  # processors since 2013: without its fused multiply-add, each one is a slow call
endif()

# Writes a digest of `sources` in <build>/<name>, renewed when one of them changes, and sets `version` to it.
function(write_version name)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGN})
  foreach(source ${ARGN})
    file(SHA256 ${source} digest)
    string(APPEND digests ${digest})
  endforeach()
  string(SHA256 version "${digests}")
  string(SUBSTRING ${version} 0 12 version)
  file(CONFIGURE OUTPUT ${CMAKE_BINARY_DIR}/${name} CONTENT "${version}\n" NEWLINE_STYLE UNIX)
  set(version ${version} PARENT_SCOPE)
endfunction()

add_subdirectory(ppc)
add_subdirectory(recomp)
add_subdirectory(runtime)

enable_testing()
add_subdirectory(tests)
