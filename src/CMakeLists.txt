cmake_minimum_required(VERSION 3.21)

project(embr-ux-core VERSION 0.1.0 LANGUAGES CXX
    DESCRIPTION "embr::ux core"
    HOMEPAGE_URL "https://github.com/embr-ux/core"
    )

include(../tools/cmake/setvars.cmake)

CPMAddPackage("gh:malachi-iot/embr@0.4.10-alpha1")
# 14DEC26 DEBT: Let embr grab estd because it needs slightly-ahead-of-alpha1
#CPMAddPackage("gh:malachi-iot/estdlib@0.8.13-alpha1")

# Manually specify prelease string, or empty for real release
estd_add_project_semver()

include(../tools/cmake/version.cmake)

set(INTERFACE_NAME ${PROJECT_NAME})

include(sources.cmake)

add_library(${INTERFACE_NAME} INTERFACE)
add_library(embr::ux::core ALIAS ${INTERFACE_NAME})

target_sources(${INTERFACE_NAME} INTERFACE ${SOURCE_FILES})

target_compile_features(${INTERFACE_NAME} INTERFACE cxx_std_17)

target_link_libraries(${INTERFACE_NAME} INTERFACE estd embr-interface)

target_include_directories(${INTERFACE_NAME} INTERFACE include)
