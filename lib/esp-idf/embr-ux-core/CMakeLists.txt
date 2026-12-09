# Mirrors embr-iot/coap: wraps src/ rather than being a "pure cmake component"
include(${CMAKE_CURRENT_LIST_DIR}/../../../tools/cmake/setvars.cmake)
include(${ROOT_DIR}/src/sources.cmake)

list(TRANSFORM SOURCE_FILES PREPEND ${ROOT_DIR}/src/)
list(APPEND SOURCE_FILES ${CMAKE_CURRENT_LIST_DIR}/src/scheduler/idf.cpp)

idf_component_register(
    SRCS ${SOURCE_FILES}
    INCLUDE_DIRS ${ROOT_DIR}/src/include ${CMAKE_CURRENT_LIST_DIR}/include
    REQUIRES embr estd
    )
