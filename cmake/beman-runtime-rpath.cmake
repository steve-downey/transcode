# cmake/beman-runtime-rpath.cmake                                 -*-CMake-*-
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

include_guard(GLOBAL)

# Run the build tree's binaries against the C++ runtime they were linked with.
#
# A GCC built and installed outside the system prefix (`~/install/gcc-16`, say)
# links against its own libstdc++, which is newer than the system's.  The
# loader does not know that directory, so the tests, examples and benchmarks
# fail before `main` with "version `GLIBCXX_3.4.NN' not found" -- including
# when CTest's test discovery runs them during the build.  A Clang pointed at
# that GCC through `CMAKE_CXX_COMPILER_EXTERNAL_TOOLCHAIN` has the same problem.
#
# Nothing here names a path.  The compiler is asked where the libstdc++ it links
# against lives (`-print-file-name=libstdc++.so`), and that directory goes on
# `CMAKE_BUILD_RPATH`.  For a system compiler the answer is a directory such as
# `/usr/lib/gcc/x86_64-linux-gnu/15`, which holds the link-time `libstdc++.so`
# but not the `libstdc++.so.6` the loader wants, so the entry is inert and the
# system library is used as before.  When a compiler that is a local build
# today becomes a system package, the same thing happens without a change here.
#
# `CMAKE_BUILD_RPATH` applies only to binaries in the build tree; installed
# files are unaffected.  Include this after `project()`, before any target is
# defined: the probe needs the compiler CMake detected, and targets copy
# `CMAKE_BUILD_RPATH` when they are created.

if(
    WIN32
    OR APPLE
    OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$"
)
    return()
endif()

set(_beman_runtime_probe "${CMAKE_CXX_COMPILER}")
if(
    CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
    AND CMAKE_CXX_COMPILER_EXTERNAL_TOOLCHAIN
)
    list(
        APPEND _beman_runtime_probe
        "--gcc-toolchain=${CMAKE_CXX_COMPILER_EXTERNAL_TOOLCHAIN}"
    )
endif()

execute_process(
    COMMAND ${_beman_runtime_probe} -print-file-name=libstdc++.so
    OUTPUT_VARIABLE _beman_runtime_libstdcxx
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _beman_runtime_result
    ERROR_QUIET
)

# A compiler that cannot find the file echoes the bare name back.
if(
    _beman_runtime_result EQUAL 0
    AND IS_ABSOLUTE "${_beman_runtime_libstdcxx}"
    AND EXISTS "${_beman_runtime_libstdcxx}"
)
    file(REAL_PATH "${_beman_runtime_libstdcxx}" _beman_runtime_libstdcxx)
    cmake_path(
        GET _beman_runtime_libstdcxx
        PARENT_PATH _beman_runtime_libdir
    )
    if(NOT _beman_runtime_libdir IN_LIST CMAKE_BUILD_RPATH)
        list(APPEND CMAKE_BUILD_RPATH "${_beman_runtime_libdir}")
    endif()
    message(STATUS "C++ runtime for build-tree binaries: ${_beman_runtime_libdir}")
endif()

unset(_beman_runtime_probe)
unset(_beman_runtime_libstdcxx)
unset(_beman_runtime_result)
unset(_beman_runtime_libdir)
