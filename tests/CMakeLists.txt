cmake_minimum_required(VERSION 3.24)

# Qt Test targets, registered with ctest. Run: ctest --test-dir build/<preset> -C Release
find_package(Qt6 REQUIRED COMPONENTS Core Test)

add_executable(smoke_test smoke_test.cpp)
target_link_libraries(smoke_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME smoke COMMAND smoke_test)
