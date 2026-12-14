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
        src/main.cpp
        src/Nodes.cpp
        src/FileSystem.cpp
        src/FileSystemStorage.cpp
        src/Console.cpp
)
target_include_directories(FileSystem PRIVATE include)

add_executable(FileSystem_tests
        src/Nodes.cpp
        src/FileSystem.cpp
        src/FileSystemStorage.cpp
        src/Console.cpp
        tests/g_tests.cpp
)
target_include_directories(FileSystem_tests PRIVATE include)
target_link_libraries(FileSystem_tests PRIVATE GTest::gtest_main)

