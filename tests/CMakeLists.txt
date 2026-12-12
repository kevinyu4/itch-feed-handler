include(GoogleTest)

add_executable(toolchain_test toolchain_test.cpp)
target_link_libraries(toolchain_test PRIVATE GTest::gtest_main itch_warnings)
gtest_discover_tests(toolchain_test)

add_executable(itch_test itch/framing_test.cpp)
target_link_libraries(itch_test PRIVATE itch GTest::gtest_main itch_warnings)
gtest_discover_tests(itch_test)
