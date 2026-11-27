cmake_minimum_required(VERSION 3.24)

# Qt Test targets, registered with ctest. Run: ctest --test-dir build/<preset> -C Release
find_package(Qt6 REQUIRED COMPONENTS Core Test)

add_executable(tst_vsp_roundtrip tst_vsp_roundtrip.cpp)
target_compile_definitions(tst_vsp_roundtrip PRIVATE
    VSAFT_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_link_libraries(tst_vsp_roundtrip PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME vsp_roundtrip COMMAND tst_vsp_roundtrip)
