cmake_minimum_required(VERSION 4.3)
project(FileSystem)

set(CMAKE_CXX_STANDARD 17)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/googletest/CMakeLists.txt")
    add_subdirectory(googletest)
else()
    include(FetchContent)
    FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.17.0
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(FileSystem
        main.cpp
        Nodes.cpp
        FileSystem.cpp
        FileSystemStorage.cpp
        Console.cpp
)
add_executable(FileSystem_tests
        Nodes.cpp
        FileSystem.cpp
        FileSystemStorage.cpp
        Console.cpp
        g_tests.cpp
)
target_link_libraries(FileSystem_tests PRIVATE GTest::gtest_main)

