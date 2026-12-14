cmake_minimum_required(VERSION 3.21)

project(embr-ux-core VERSION 0.1.0 LANGUAGES CXX
    DESCRIPTION "embr::ux core"
    HOMEPAGE_URL "https://github.com/embr-ux/core"
    )

include(../tools/cmake/setvars.cmake)

CPMAddPackage("gh:malachi-iot/estdlib@0.8.13-alpha1")
# Ahead of embr pin used in embr-iot/coap, nabs AGGRESSIVE_INLINE things
CPMAddPackage("gh:malachi-iot/embr#75ac22cd918b48ad190791f4ae3bdd97d5235ff4")

set(INTERFACE_NAME ${PROJECT_NAME})

include(sources.cmake)

add_library(${INTERFACE_NAME} INTERFACE)
add_library(embr::ux::core ALIAS ${INTERFACE_NAME})

target_sources(${INTERFACE_NAME} INTERFACE ${SOURCE_FILES})

target_compile_features(${INTERFACE_NAME} INTERFACE cxx_std_17)

target_link_libraries(${INTERFACE_NAME} INTERFACE estd embr-interface)

target_include_directories(${INTERFACE_NAME} INTERFACE include)
