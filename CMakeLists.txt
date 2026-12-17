cmake_minimum_required(VERSION 3.20)

set(BSL_VERSION "0.1.0" CACHE STRING "Plugin version, MAJOR.MINOR.PATCH")
if(NOT BSL_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "BSL_VERSION must be MAJOR.MINOR.PATCH, got '${BSL_VERSION}'")
endif()
project(BioshockStreamLimit VERSION ${BSL_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The pure patch logic builds anywhere, so its test also runs off Windows.
add_library(bsl_patch STATIC src/patch.cpp)
target_include_directories(bsl_patch PUBLIC src)

if(WIN32)
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
        message(FATAL_ERROR "BioShock Remastered is 32-bit: configure with -A Win32")
    endif()
    enable_language(RC)
    # Static CRT: players need no Visual C++ redistributable.
    set_property(TARGET bsl_patch PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

    add_library(BioshockStreamLimit SHARED src/main.cpp src/plugin.rc)
    target_link_libraries(BioshockStreamLimit PRIVATE bsl_patch)
    target_compile_definitions(BioshockStreamLimit PRIVATE
        BSL_VERSION="${PROJECT_VERSION}"
        BSL_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
        BSL_VERSION_MINOR=${PROJECT_VERSION_MINOR}
        BSL_VERSION_PATCH=${PROJECT_VERSION_PATCH})
    set_target_properties(BioshockStreamLimit PROPERTIES
        PREFIX ""
        SUFFIX ".asi"
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(patch_test tests/patch_test.cpp)
    target_link_libraries(patch_test PRIVATE bsl_patch)
    if(WIN32)
        set_property(TARGET patch_test PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    add_test(NAME patch_test COMMAND patch_test)
endif()
