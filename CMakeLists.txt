cmake_minimum_required(VERSION 3.25)

project(
    SkyrimVRHavokMaterialGuard
    VERSION 1.0.0
    DESCRIPTION "Bounds-check Skyrim VR Havok compressed-mesh material lookups"
    LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "SkyrimVRHavokMaterialGuard is a Windows SKSEVR plugin.")
endif()

include(CTest)
include(FetchContent)

set(
    COMMONLIBSSE_NG_SOURCE_DIR
    ""
    CACHE PATH "Optional path to a CommonLibSSE-NG v6.1.1 source checkout")

set(ENABLE_SKYRIM_SE OFF CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE OFF CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR ON CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_XBYAK OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_PATCH_SAFETY OFF CACHE BOOL "" FORCE)

if(COMMONLIBSSE_NG_SOURCE_DIR)
    if(NOT EXISTS "${COMMONLIBSSE_NG_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "COMMONLIBSSE_NG_SOURCE_DIR does not contain CommonLibSSE-NG.")
    endif()
    add_subdirectory(
        "${COMMONLIBSSE_NG_SOURCE_DIR}"
        "${CMAKE_BINARY_DIR}/CommonLibSSE-NG"
        EXCLUDE_FROM_ALL)
    include("${COMMONLIBSSE_NG_SOURCE_DIR}/cmake/CommonLibSSE.cmake")
else()
    FetchContent_Declare(
        CommonLibSSE_NG
        GIT_REPOSITORY https://github.com/alandtse/CommonLibVR.git
        GIT_TAG 5ae93ea9059aae23990ad7f2cbf3a2624d85c117
        GIT_SHALLOW FALSE)
    FetchContent_MakeAvailable(CommonLibSSE_NG)
    include("${commonlibsse_ng_SOURCE_DIR}/cmake/CommonLibSSE.cmake")
endif()

add_commonlibsse_plugin(
    ${PROJECT_NAME}
    NAME "Skyrim VR Havok Material Guard"
    AUTHOR "Treatid2"
    VERSION ${PROJECT_VERSION}
    MINIMUM_SKSE_VERSION 2.0.12
    COMPATIBLE_RUNTIMES 1.4.15
    STRUCT_DEPENDENT
    SOURCES
        src/main.cpp
        src/MaterialBounds.h)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_compile_definitions(${PROJECT_NAME} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/pch.h)
target_compile_options(${PROJECT_NAME} PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX /permissive- /EHsc /utf-8 /Zi>)
target_link_options(${PROJECT_NAME} PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/DEBUG:FULL>)

set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "SkyrimVRHavokMaterialGuard")

if(BUILD_TESTING)
    add_executable(MaterialBoundsTests tests/MaterialBoundsTests.cpp)
    target_compile_features(MaterialBoundsTests PRIVATE cxx_std_23)
    target_include_directories(MaterialBoundsTests PRIVATE src)
    target_compile_options(MaterialBoundsTests PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX /permissive- /EHsc /utf-8>)
    add_test(NAME MaterialBoundsTests COMMAND MaterialBoundsTests)
endif()

install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION SKSE/Plugins)
install(FILES README.md CHANGELOG.md LICENSE LICENSE-MIT LICENSE-NOTICE.md DESTINATION .)
