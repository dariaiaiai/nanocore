# GoogleTest unit tests.
set(NANOCORE_TESTS
    test_alu
    test_decode
    test_assembler
    test_pipeline
    test_cache
)

foreach(t ${NANOCORE_TESTS})
    add_executable(${t} ${t}.cpp)
    target_link_libraries(${t} PRIVATE nanocore_lib GTest::gtest_main)
    target_compile_options(${t} PRIVATE -Wall -Wextra)
    target_compile_definitions(${t} PRIVATE
        NANOCORE_PROGRAMS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../programs")
    add_test(NAME ${t} COMMAND ${t})
endforeach()
