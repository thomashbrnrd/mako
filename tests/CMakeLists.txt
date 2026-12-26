add_executable(test_sem test_sem.cpp)
target_link_libraries(test_sem PRIVATE ppc)
add_test(NAME sem COMMAND test_sem)

add_executable(test_effects test_effects.cpp)
target_link_libraries(test_effects PRIVATE ppcrecomp_core)
add_test(NAME effects COMMAND test_effects)

# The program Dolphin ran for tests/data/semantics.bin, through our recompiler.
find_package(Python3 REQUIRED)
set(cases ${CMAKE_CURRENT_SOURCE_DIR}/data/semantics.bin)
set(maker ${CMAKE_SOURCE_DIR}/tools/dolphin_semantics.py)
set(program ${CMAKE_CURRENT_BINARY_DIR}/program)
add_custom_command(OUTPUT ${program}/gen_0000.c ${program}/table.c
                   COMMAND Python3::Interpreter ${maker} --out ${cases} --dol ${program}.dol
                   COMMAND ppcrecomp emit ${program}.dol ${program}
                   DEPENDS ppcrecomp ${cases} ${maker} VERBATIM)
add_executable(test_dolphin test_dolphin.cpp ${program}/gen_0000.c ${program}/table.c)
target_link_libraries(test_dolphin PRIVATE ppcrecomp_core)
target_compile_options(test_dolphin PRIVATE -Wno-unused-parameter -Wno-unused-variable)
# One function of 25,000 instructions: minutes to optimise fully, or to instrument (tools/checked_tests.sh).
set_source_files_properties(${program}/gen_0000.c PROPERTIES COMPILE_OPTIONS
                            "-O1;-fno-sanitize=all;-fno-profile-instr-generate;-fno-coverage-mapping")
set_target_properties(test_dolphin PROPERTIES INTERPROCEDURAL_OPTIMIZATION OFF)
add_test(NAME interpreter COMMAND test_dolphin ${cases})
add_test(NAME recompiler COMMAND test_dolphin ${cases} ${program}.dol)

add_executable(test_fiber test_fiber.cpp ../runtime/fiber.cpp)
target_include_directories(test_fiber PRIVATE ../runtime)
add_test(NAME fiber COMMAND test_fiber)
