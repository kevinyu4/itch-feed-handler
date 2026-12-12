add_library(itch itch/framing.cpp)
target_include_directories(itch PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(itch PRIVATE itch_warnings)
