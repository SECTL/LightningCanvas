add_executable(lc_core_tests core_tests.cpp)
target_link_libraries(lc_core_tests PRIVATE lc::core)
set_target_properties(lc_core_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)

add_test(NAME lc_core_tests COMMAND lc_core_tests)
