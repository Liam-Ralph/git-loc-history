find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)

find_path(
    LOCHISTORY_INCLUDE_PATH
    NAMES lochistory.hpp
    HINTS "${CMAKE_SOURCE_DIR}/liblochistory-1.0.0/src"
)

find_library(
    LOCHISTORY_LIBRARY
    NAMES liblochistory.a lochistory
    HINTS "${CMAKE_SOURCE_DIR}/liblochistory-1.0.0/build"
)

find_library(
    LIBGIT2_STATIC_LIBRARY
    NAMES libgit2.a
    HINTS "${CMAKE_SOURCE_DIR}/liblochistory-1.0.0/libgit2-1.9.7/build"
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

    set(
        LOCHISTORY_LIBRARIES
        "${LOCHISTORY_LIBRARY}"
        "${LIBGIT2_STATIC_LIBRARY}"
        OpenSSL::SSL
        OpenSSL::Crypto
        ZLIB::ZLIB
        Threads::Threads
    )
endif()

mark_as_advanced(LIBGIT2_STATIC_LIBRARY)
