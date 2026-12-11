cmake_minimum_required(VERSION 3.24)

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
project(StolenFire VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

FetchContent_Declare(clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG 1a1f724153f7fe9960804b045d8d708f3eb29ac3
    GIT_SHALLOW OFF)
FetchContent_MakeAvailable(clap-juce-extensions)

option(STOLENFIRE_BUILD_TESTS "Build Catch2 tests" ON)
if(STOLENFIRE_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.7.1
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(Catch2)
    enable_testing()
endif()

add_subdirectory(shared/StolenFireUI)
add_subdirectory(shared/OddlyUI)
add_subdirectory(plugins/Ember)
add_subdirectory(plugins/Crush)
