find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBGIT2 REQUIRED IMPORTED_TARGET libgit2)

find_path(
    LOCHISTORY_INCLUDE_PATH
    NAMES lochistory.hpp
    HINTS "${CMAKE_SOURCE_DIR}/liblochistory/src"
)

find_library(
    LOCHISTORY_LIBRARY
    NAMES liblochistory.a lochistory
    HINTS "${CMAKE_SOURCE_DIR}/liblochistory/build"
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(
    lochistory
    REQUIRED_VARS LOCHISTORY_LIBRARY LOCHISTORY_INCLUDE_PATH
)

if (LOCHISTORY_FOUND)
    set(LOCHISTORY_INCLUDE_DIR "${LOCHISTORY_INCLUDE_PATH}")
    set(LOCHISTORY_INCLUDE_DIRS "${LOCHISTORY_INCLUDE_PATH}")
    set(LOCHISTORY_LIBRARIES
        "${LOCHISTORY_LIBRARY}"
        PkgConfig::LIBGIT2
    )
endif()
