cmake_minimum_required(VERSION 3.16)
project(tradesocio_order_matching_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_library(engine
    src/matching_engine.cpp
    src/concurrent_engine.cpp
)

target_include_directories(engine PUBLIC src)
target_link_libraries(engine PUBLIC Threads::Threads)

add_executable(order_matching_app
    src/main.cpp
)
target_link_libraries(order_matching_app PRIVATE engine)

add_executable(engine_tests
    tests/test_matching_engine.cpp
)
target_link_libraries(engine_tests PRIVATE engine)