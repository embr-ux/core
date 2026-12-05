cmake_minimum_required(VERSION 3.16)

if(ESP_PLATFORM)
    include(${CMAKE_CURRENT_LIST_DIR}/lib/esp-idf/embr-ux-core/CMakeLists.txt)
else()
    set(EMBR_UX_CORE_BUILD_TESTS OFF CACHE BOOL "Build embr::ux core tests")

    project(embr-ux-core-meta)

    if(EMBR_UX_CORE_BUILD_TESTS OR PROJECT_IS_TOP_LEVEL)
        add_subdirectory(test/catch catch)
    else()
        add_subdirectory(src embr-ux-core)
    endif()
endif()
