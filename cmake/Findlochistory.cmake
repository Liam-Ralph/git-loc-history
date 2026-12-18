find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBGIT2 REQUIRED IMPORTED_TARGET libgit2)

find_path(
    LOCHISTORY_INCLUDE_PATH
    NAMES lochistory.hpp
    HINTS
        "${CMAKE_SOURCE_DIR}/liblochistory-1.0.0/src"
        "${CMAKE_SOURCE_DIR}/liblochistory/src"
)

find_library(
    LOCHISTORY_LIBRARY
    NAMES liblochistory.a lochistory
    HINTS
        "${CMAKE_SOURCE_DIR}/liblochistory-1.0.0/build"
        "${CMAKE_SOURCE_DIR}/liblochistory/build"
)

find_library(
    LIBGIT2_STATIC_LIBRARY
    NAMES libgit2.a
    HINTS
        "${CMAKE_SOURCE_DIR}/liblochistory-1.0.0/libgit2-1.9.7/build"
        "${CMAKE_SOURCE_DIR}/liblochistory/libgit2-1.9.7/build"
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(
    lochistory
    REQUIRED_VARS
        LOCHISTORY_LIBRARY
        LOCHISTORY_INCLUDE_PATH
        LIBGIT2_STATIC_LIBRARY
)

if (LOCHISTORY_FOUND)
    set(LOCHISTORY_INCLUDE_DIR "${LOCHISTORY_INCLUDE_PATH}")
    set(LOCHISTORY_INCLUDE_DIRS "${LOCHISTORY_INCLUDE_PATH}")

    set(LIBGIT2_STATIC_DEPENDENCIES ${LIBGIT2_STATIC_LIBRARIES})
    list(REMOVE_ITEM LIBGIT2_STATIC_DEPENDENCIES git2 llhttp)
    set(
        LOCHISTORY_LIBRARIES
        "${LOCHISTORY_LIBRARY}"
        "${LIBGIT2_STATIC_LIBRARY}"
        ${LIBGIT2_STATIC_DEPENDENCIES}
    )
endif()

mark_as_advanced(LIBGIT2_STATIC_LIBRARY)
