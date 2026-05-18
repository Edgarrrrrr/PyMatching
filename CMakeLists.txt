cmake_minimum_required(VERSION 3.4...3.18)
project(PyMatching2)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
option(PYMATCHING_ENABLE_TECO "Build optional Teco SDAA offload helpers" OFF)
if(PYMATCHING_ENABLE_TECO)
    find_program(TECOCC_EXECUTABLE tecocc)
    if(NOT TECOCC_EXECUTABLE)
        message(FATAL_ERROR "PYMATCHING_ENABLE_TECO=ON requires tecocc in PATH")
    endif()
endif()

include_directories(src)
set(CMAKE_CXX_STANDARD 20 CACHE STRING "C++ version selection")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(SIMD_WIDTH 128)
if (NOT(MSVC))
    if (CMAKE_SYSTEM_PROCESSOR MATCHES x86_64)
         set(ARCH_OPT "-O3" "-mno-avx2")
    else ()
         set(ARCH_OPT "-O3")
    endif ()
else ()
    set(ARCH_OPT "-O2")
    # https://stackoverflow.com/a/8591946 (RTC1 incompatible with O2 flag)
    STRING (REGEX REPLACE "/RTC(su|[1su])" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif ()

include(FetchContent)
FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG release-1.12.1
)

FetchContent_MakeAvailable(googletest)

FetchContent_Declare(stim
        GIT_REPOSITORY https://github.com/quantumlib/Stim.git 
        GIT_TAG 1320ad7eac7de34d2e9c70daa44fbc6d84174450)
FetchContent_MakeAvailable(stim)
if (NOT (MSVC))
    target_compile_options(libstim PRIVATE -fno-strict-aliasing -fPIC ${ARCH_OPT})
else ()
    target_compile_options(libstim PRIVATE -fPIC ${ARCH_OPT})
endif ()

set(SOURCE_FILES_NO_MAIN
        src/pymatching/sparse_blossom/driver/namespaced_main.cc
        src/pymatching/sparse_blossom/driver/mwpm_decoding.cc
        src/pymatching/sparse_blossom/flooder/graph.cc
        src/pymatching/sparse_blossom/flooder/detector_node.cc
        src/pymatching/sparse_blossom/flooder_matcher_interop/compressed_edge.cc
        src/pymatching/sparse_blossom/flooder/graph_fill_region.cc
        src/pymatching/sparse_blossom/flooder/match.cc
        src/pymatching/sparse_blossom/flooder/graph_flooder.cc
        src/pymatching/sparse_blossom/matcher/alternating_tree.cc
        src/pymatching/sparse_blossom/matcher/mwpm.cc
        src/pymatching/sparse_blossom/flooder_matcher_interop/region_edge.cc
        src/pymatching/sparse_blossom/flooder_matcher_interop/mwpm_event.cc
        src/pymatching/sparse_blossom/tracker/flood_check_event.cc
        src/pymatching/sparse_blossom/diagram/animation_main.cc
        src/pymatching/sparse_blossom/diagram/mwpm_diagram.cc
        src/pymatching/sparse_blossom/search/search_graph.cc
        src/pymatching/sparse_blossom/search/search_detector_node.cc
        src/pymatching/sparse_blossom/search/search_flooder.cc
        src/pymatching/sparse_blossom/driver/user_graph.cc
        src/pymatching/rand/rand_gen.cc
        )

set(TEST_FILES
        src/pymatching/sparse_blossom/driver/namespaced_main.test.cc
        src/pymatching/sparse_blossom/driver/mwpm_decoding.test.cc
        src/pymatching/sparse_blossom/flooder_matcher_interop/varying.test.cc
        src/pymatching/sparse_blossom/flooder/graph.test.cc
        src/pymatching/sparse_blossom/flooder/detector_node.test.cc
        src/pymatching/sparse_blossom/flooder_matcher_interop/compressed_edge.test.cc
        src/pymatching/sparse_blossom/flooder/graph_fill_region.test.cc
        src/pymatching/sparse_blossom/flooder/match.test.cc
        src/pymatching/sparse_blossom/flooder/graph_flooder.test.cc
        src/pymatching/sparse_blossom/matcher/alternating_tree.test.cc
        src/pymatching/sparse_blossom/matcher/mwpm.test.cc
        src/pymatching/sparse_blossom/tracker/flood_check_event.test.cc
        src/pymatching/sparse_blossom/tracker/radix_heap_queue.test.cc
        src/pymatching/sparse_blossom/flooder_matcher_interop/mwpm_event.test.cc
        src/pymatching/sparse_blossom/tracker/queued_event_tracker.test.cc
        src/pymatching/sparse_blossom/tracker/cyclic.test.cc
        src/pymatching/sparse_blossom/diagram/mwpm_diagram.test.cc
        src/pymatching/sparse_blossom/search/search_graph.test.cc
        src/pymatching/sparse_blossom/search/search_flooder.test.cc
        src/pymatching/sparse_blossom/driver/user_graph.test.cc
        )

set(PERF_FILES
        src/pymatching/perf/main.perf.cc
        src/pymatching/perf/util.perf.cc
        src/pymatching/sparse_blossom/driver/mwpm_decoding.perf.cc
        src/pymatching/sparse_blossom/driver/user_graph.perf.cc
        src/pymatching/sparse_blossom/flooder_matcher_interop/varying.perf.cc
        src/pymatching/sparse_blossom/tracker/radix_heap_queue.perf.cc
        )

set(PYTHON_API_FILES
        src/pymatching/sparse_blossom/driver/user_graph.pybind.cc
        src/pymatching/rand/rand_gen.pybind.cc
        src/pymatching/pymatching.pybind.cc
        )

add_executable(pymatching src/main.cc ${SOURCE_FILES_NO_MAIN})

target_compile_options(pymatching PRIVATE ${ARCH_OPT})
if (NOT (MSVC))
    target_link_options(pymatching PRIVATE -pthread ${ARCH_OPT})
endif ()
target_link_libraries(pymatching libstim)
install(TARGETS pymatching RUNTIME DESTINATION bin)

enable_testing()

add_executable(pymatching_tests ${SOURCE_FILES_NO_MAIN} ${TEST_FILES})
target_compile_options(pymatching_tests PRIVATE -fsanitize=address -g -fsanitize=undefined -fno-omit-frame-pointer -coverage)
if (NOT (MSVC))
    target_link_options(pymatching_tests PRIVATE -pthread -fsanitize=address -fsanitize=undefined -coverage)
else ()
    target_link_options(pymatching_tests PRIVATE -fsanitize=address -fsanitize=undefined -coverage)
endif ()
target_link_libraries(pymatching_tests GTest::gtest_main GTest::gmock_main libstim)

add_executable(pymatching_perf ${SOURCE_FILES_NO_MAIN} ${PERF_FILES})
target_compile_options(pymatching_perf PRIVATE ${ARCH_OPT})
if (NOT (MSVC))
    target_link_options(pymatching_perf PRIVATE -pthread -O3)
endif ()
target_link_libraries(pymatching_perf libstim)

add_library(libpymatching ${SOURCE_FILES_NO_MAIN})
set_target_properties(libpymatching PROPERTIES PREFIX "")
target_include_directories(libpymatching PUBLIC src)
target_compile_options(libpymatching PRIVATE ${ARCH_OPT} -fPIC)
if(NOT(MSVC))
    target_link_options(libpymatching PRIVATE -pthread -O3)
endif()
target_link_libraries(libpymatching libstim)
install(TARGETS libpymatching LIBRARY DESTINATION)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/src/" DESTINATION "include" FILES_MATCHING PATTERN "*.h" PATTERN "*.inl")

if(PYMATCHING_ENABLE_TECO)
    set(TECO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/teco")

    file(GLOB_RECURSE TECO_DEVICE_HEADERS CONFIGURE_DEPENDS
        "${TECO_DIR}/*.h")

    # ---- Host-side adapter compiled by the normal C++ toolchain ----
    set(TECO_HOST_SOURCES
        "${TECO_DIR}/teco_decoder.cc")
    set(TECO_HOST_TEST_SOURCES
        "${TECO_DIR}/dev/pm_dev.test.cc"
        "${TECO_DIR}/teco_decoder.test.cc")

    # ---- TECO runtime object: compiled by tecocc, links against libsdaart ----
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/teco_host_runtime.o"
        COMMAND
            "${TECOCC_EXECUTABLE}"
            -DPYMATCHING_ENABLE_TECO=1
            -std=c++17
            -c
            -fPIC
            "${TECO_DIR}/kernels/teco_host_runtime.scpp"
            -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
            -o "${CMAKE_CURRENT_BINARY_DIR}/teco_host_runtime.o"
        DEPENDS
            "${TECO_DIR}/kernels/teco_host_runtime.scpp"
            "${TECO_DIR}/kernels/teco_decode_kernel.scpp"
            ${TECO_DEVICE_HEADERS}
        COMMENT "Compiling PyMatching Teco host runtime via tecocc"
        VERBATIM)
    set_source_files_properties(
        "${CMAKE_CURRENT_BINARY_DIR}/teco_host_runtime.o"
        PROPERTIES GENERATED TRUE EXTERNAL_OBJECT TRUE)
    add_library(pymatching_teco_runtime STATIC
        "${CMAKE_CURRENT_BINARY_DIR}/teco_host_runtime.o")
    set_target_properties(pymatching_teco_runtime PROPERTIES LINKER_LANGUAGE CXX)
    target_link_directories(pymatching_teco_runtime PUBLIC "$ENV{SDAA_HOME}/lib64")
    target_link_libraries(pymatching_teco_runtime PUBLIC sdaart sddev tecogdbsym dl rt pthread)

    # ---- Standalone kernel smoke binary (built by tecocc) ----
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_decode_kernel.out"
        COMMAND
            "${TECOCC_EXECUTABLE}"
            -std=c++17
            "${TECO_DIR}/kernels/teco_decode_kernel.scpp"
            -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
            -o "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_decode_kernel.out"
        DEPENDS
            "${TECO_DIR}/kernels/teco_decode_kernel.scpp"
            ${TECO_DEVICE_HEADERS}
        COMMENT "Compiling PyMatching Teco standalone kernel smoke binary"
        VERBATIM)
    add_custom_target(pymatching_teco_kernel ALL
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_decode_kernel.out")

    # ---- Leaf-layer-only tecocc TU (Stage 3) ----
    set(TECO_LEAVES_DEVICE_SCPP "${TECO_DIR}/kernels/teco_leaves_device.scpp")
    set(TECO_LEAVES_UPSTREAM
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/ints.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/arena.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/tracker/cyclic.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/tracker/flood_check_event.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/tracker/flood_check_event.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/tracker/queued_event_tracker.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/tracker/radix_heap_queue.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder_matcher_interop/varying.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder_matcher_interop/varying.inl"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder_matcher_interop/compressed_edge.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder_matcher_interop/compressed_edge.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder_matcher_interop/region_edge.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder_matcher_interop/region_edge.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder_matcher_interop/mwpm_event.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder_matcher_interop/mwpm_event.cc")
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_leaves_device.out"
        COMMAND
            "${TECOCC_EXECUTABLE}"
            -std=c++17
            "${TECO_LEAVES_DEVICE_SCPP}"
            -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
            -o "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_leaves_device.out"
        DEPENDS
            "${TECO_LEAVES_DEVICE_SCPP}"
            ${TECO_LEAVES_UPSTREAM}
            ${TECO_DEVICE_HEADERS}
        COMMENT "Compiling PyMatching Teco leaves-layer smoke binary"
        VERBATIM)
    add_custom_target(pymatching_teco_leaves ALL
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_leaves_device.out")

    # ---- Flooder-layer tecocc TU (Stage 4) ----
    set(TECO_FLOODER_DEVICE_SCPP "${TECO_DIR}/kernels/teco_flooder_device.scpp")
    set(TECO_FLOODER_UPSTREAM
        ${TECO_LEAVES_UPSTREAM}
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/match.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/match.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/detector_node.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/detector_node.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/graph_fill_region.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/graph_fill_region.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/graph.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/graph.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/graph_flooder.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/flooder/graph_flooder.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/matcher/alternating_tree.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/arena.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/driver/implied_weights.h")
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_flooder_device.out"
        COMMAND
            "${TECOCC_EXECUTABLE}"
            -std=c++17
            "${TECO_FLOODER_DEVICE_SCPP}"
            -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
            -o "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_flooder_device.out"
        DEPENDS
            "${TECO_FLOODER_DEVICE_SCPP}"
            ${TECO_FLOODER_UPSTREAM}
            ${TECO_DEVICE_HEADERS}
        COMMENT "Compiling PyMatching Teco flooder-layer smoke binary"
        VERBATIM)
    add_custom_target(pymatching_teco_flooder ALL
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_flooder_device.out")

    # ---- Matcher-layer tecocc TU (Stage 5) ----
    set(TECO_MATCHER_DEVICE_SCPP "${TECO_DIR}/kernels/teco_matcher_device.scpp")
    set(TECO_MATCHER_UPSTREAM
        ${TECO_FLOODER_UPSTREAM}
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/matcher/alternating_tree.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/matcher/alternating_tree.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/matcher/mwpm.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/matcher/mwpm.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/search/search_detector_node.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/search/search_detector_node.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/search/search_graph.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/search/search_graph.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/search/search_flooder.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/search/search_flooder.cc")
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_matcher_device.out"
        COMMAND
            "${TECOCC_EXECUTABLE}"
            -std=c++17
            "${TECO_MATCHER_DEVICE_SCPP}"
            -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
            -o "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_matcher_device.out"
        DEPENDS
            "${TECO_MATCHER_DEVICE_SCPP}"
            ${TECO_MATCHER_UPSTREAM}
            ${TECO_DEVICE_HEADERS}
        COMMENT "Compiling PyMatching Teco matcher-layer smoke binary"
        VERBATIM)
    add_custom_target(pymatching_teco_matcher ALL
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_matcher_device.out")

    # ---- Driver-layer tecocc TU (Stage 6) ----
    set(TECO_DRIVER_DEVICE_SCPP "${TECO_DIR}/kernels/teco_driver_device.scpp")
    set(TECO_DRIVER_UPSTREAM
        ${TECO_MATCHER_UPSTREAM}
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/driver/mwpm_decoding.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/pymatching/sparse_blossom/driver/mwpm_decoding.cc")
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_driver_device.out"
        COMMAND
            "${TECOCC_EXECUTABLE}"
            -std=c++17
            "${TECO_DRIVER_DEVICE_SCPP}"
            -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
            -o "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_driver_device.out"
        DEPENDS
            "${TECO_DRIVER_DEVICE_SCPP}"
            ${TECO_DRIVER_UPSTREAM}
            ${TECO_DEVICE_HEADERS}
        COMMENT "Compiling PyMatching Teco driver-layer smoke binary"
        VERBATIM)
    add_custom_target(pymatching_teco_driver ALL
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_driver_device.out")

    add_dependencies(pymatching_tests pymatching_teco_leaves pymatching_teco_flooder pymatching_teco_matcher pymatching_teco_driver)

    target_compile_definitions(pymatching_tests
        PRIVATE
            "PYMATCHING_TECO_LEAVES_SMOKE=\"${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_leaves_device.out\""
            "PYMATCHING_TECO_FLOODER_SMOKE=\"${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_flooder_device.out\""
            "PYMATCHING_TECO_MATCHER_SMOKE=\"${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_matcher_device.out\""
            "PYMATCHING_TECO_DRIVER_SMOKE=\"${CMAKE_CURRENT_BINARY_DIR}/pymatching_teco_driver_device.out\"")

    # ---- Attach the host adapter and runtime to every consumer target ----
    target_sources(pymatching         PRIVATE ${TECO_HOST_SOURCES})
    target_sources(pymatching_tests   PRIVATE ${TECO_HOST_SOURCES} ${TECO_HOST_TEST_SOURCES})
    target_sources(pymatching_perf    PRIVATE ${TECO_HOST_SOURCES})
    target_sources(libpymatching      PRIVATE ${TECO_HOST_SOURCES})

    target_compile_definitions(pymatching        PRIVATE PYMATCHING_ENABLE_TECO=1)
    target_compile_definitions(pymatching_tests  PRIVATE PYMATCHING_ENABLE_TECO=1)
    target_compile_definitions(pymatching_perf   PRIVATE PYMATCHING_ENABLE_TECO=1)
    target_compile_definitions(libpymatching     PRIVATE PYMATCHING_ENABLE_TECO=1)

    target_link_libraries(pymatching       pymatching_teco_runtime)
    target_link_libraries(pymatching_tests pymatching_teco_runtime)
    target_link_libraries(pymatching_perf  pymatching_teco_runtime)
    target_link_libraries(libpymatching    pymatching_teco_runtime)
endif()

include(GoogleTest)
gtest_discover_tests(pymatching_tests DISCOVERY_MODE PRE_TEST)

IF(EXISTS ${CMAKE_CURRENT_LIST_DIR}/pybind11/CMakeLists.txt)
    add_subdirectory(pybind11)
    pybind11_add_module(_cpp_pymatching ${PYTHON_API_FILES} ${SOURCE_FILES_NO_MAIN})
    target_link_libraries(_cpp_pymatching PRIVATE libstim)
    target_compile_options(_cpp_pymatching PRIVATE ${ARCH_OPT})
    if(PYMATCHING_ENABLE_TECO)
        target_compile_definitions(_cpp_pymatching PRIVATE PYMATCHING_ENABLE_TECO=1)
        target_link_libraries(_cpp_pymatching PRIVATE pymatching_teco_runtime)
    endif()
else()
    message("WARNING: Skipped the pybind11 module _cpp_pymatching because the `pybind11` git submodule isn't present. To fix, run `git submodule update --init --recursive`")
endif()

# EXAMPLE_VERSION_INFO is defined by setup.py and passed into the C++ code as a
# define (VERSION_INFO) here.
#target_compile_definitions(_cpp_pymatching
#        PRIVATE VERSION_INFO=${PYMATCHING_VERSION_INFO})
