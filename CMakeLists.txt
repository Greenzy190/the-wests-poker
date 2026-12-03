cmake_minimum_required(VERSION 3.16)
project(the_wests_poker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE AND EXISTS "/opt/homebrew")
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")
endif()

find_package(raylib CONFIG REQUIRED)

add_executable(the_wests_poker
    main.cpp
    poker.cpp
    inventory.cpp
    scoring.cpp
    render.cpp
)
target_link_libraries(the_wests_poker PRIVATE raylib)

enable_testing()
add_executable(poker_tests
    tests/test_poker.cpp
    poker.cpp
    inventory.cpp
    scoring.cpp
)
target_include_directories(poker_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME poker_tests COMMAND poker_tests)
