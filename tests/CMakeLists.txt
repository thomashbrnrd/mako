add_executable(test_sem test_sem.cpp)
target_link_libraries(test_sem PRIVATE ppc)
add_test(NAME sem COMMAND test_sem)

add_executable(test_effects test_effects.cpp)
target_link_libraries(test_effects PRIVATE ppcrecomp_core)
add_test(NAME effects COMMAND test_effects)

add_executable(test_sides test_sides.cpp)
target_include_directories(test_sides PRIVATE ${PROJECT_SOURCE_DIR}/runtime)
add_test(NAME sides COMMAND test_sides)

add_executable(test_remote test_remote.cpp ../runtime/bluetooth.cpp ../runtime/wii_remote.cpp
               ../runtime/nand.cpp)
target_include_directories(test_remote PRIVATE ../runtime)
add_test(NAME remote COMMAND test_remote)

# The program Dolphin ran for tests/data/semantics.bin, through our recompiler.
find_package(Python3 REQUIRED)
set(cases ${CMAKE_CURRENT_SOURCE_DIR}/data/semantics.bin)
set(maker ${CMAKE_SOURCE_DIR}/tools/dolphin_semantics.py)
set(program ${CMAKE_CURRENT_BINARY_DIR}/program)
add_custom_command(OUTPUT ${program}/gen_0000.c ${program}/table.c
                   COMMAND Python3::Interpreter ${maker} --out ${cases} --dol ${program}.dol
                   COMMAND ppcrecomp emit ${program}.dol ${program}
                   DEPENDS ppcrecomp ${cases} ${maker} VERBATIM)
add_executable(test_dolphin test_dolphin.cpp ../runtime/game.cpp ${program}/gen_0000.c ${program}/table.c)
target_include_directories(test_dolphin PRIVATE ../runtime)
target_compile_definitions(test_dolphin PRIVATE PPC_LINKED_GAME)
target_link_libraries(test_dolphin PRIVATE ppcrecomp_core)
target_compile_options(test_dolphin PRIVATE -Wno-unused-parameter -Wno-unused-variable)
# One function of 25,000 instructions: minutes to optimise fully, or to instrument (tools/checked_tests.sh).
set_source_files_properties(${program}/gen_0000.c PROPERTIES COMPILE_OPTIONS
                            "-O1;-fno-sanitize=all;-fno-profile-instr-generate;-fno-coverage-mapping")
set_target_properties(test_dolphin PROPERTIES INTERPROCEDURAL_OPTIMIZATION OFF)
add_test(NAME interpreter COMMAND test_dolphin ${cases})
add_test(NAME recompiler COMMAND test_dolphin ${cases} ${program}.dol)
# The same, compiled by the compiler that goes with Mako (compiler/build.sh).
set(MAKO_CC "" CACHE FILEPATH "mako-cc, to test it too")
if(MAKO_CC)
  cmake_path(REPLACE_FILENAME MAKO_CC mako-cc-files OUTPUT_VARIABLE mako_cc_files)
  add_test(NAME mako-cc COMMAND ${MAKO_CC} ${mako_cc_files} ${program} ${program}.library)
  add_test(NAME compiled COMMAND test_dolphin ${cases} ${program}.dol ${program}.library)
  set_tests_properties(mako-cc PROPERTIES FIXTURES_SETUP library)
  set_tests_properties(compiled PROPERTIES FIXTURES_REQUIRED library)
endif()

add_executable(test_fiber test_fiber.cpp ../runtime/fiber.cpp)
target_include_directories(test_fiber PRIVATE ../runtime)
add_test(NAME fiber COMMAND test_fiber)
