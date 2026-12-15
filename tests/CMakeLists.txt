include(GoogleTest)

add_executable(toolchain_test toolchain_test.cpp)
target_link_libraries(toolchain_test PRIVATE GTest::gtest_main itch_warnings)
gtest_discover_tests(toolchain_test)

add_executable(net_test net/framing_test.cpp)
target_link_libraries(net_test PRIVATE net GTest::gtest_main itch_warnings)
gtest_discover_tests(net_test)
