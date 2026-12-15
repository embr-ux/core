include(${CMAKE_CURRENT_LIST_DIR}/setvars.cmake)

# Populated by CPM/FetchContent elsewhere
get_filename_component(ESTD_ROOT_DIR ${estd_SOURCE_DIR}/.. ABSOLUTE)
set(IN_DIR ${ESTD_ROOT_DIR}/tools/cmake/in)

# 14DEC26 Close, but not quite.  estd_add_project_semver doesn't handle '-' in
# project names yet
#configure_file(
#    ${IN_DIR}/version.in.h
#    ${ROOT_DIR}/src/embr/ux/core/version.h)
