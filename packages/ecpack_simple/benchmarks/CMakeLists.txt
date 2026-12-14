# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# ecpack_simple_bench: an overview of the speed of ecpack_simple (see ecpack_simple_bench.cc)
find_package(Threads REQUIRED)
add_executable(ecpack_simple_bench ecpack_simple_bench.cc)
target_link_libraries(ecpack_simple_bench PRIVATE ecpack::simple Threads::Threads)
target_compile_options(ecpack_simple_bench PRIVATE ${ECPACK_SIMPLE_OPT_FLAGS})
target_compile_definitions(ecpack_simple_bench PRIVATE NDEBUG)

# utils_bench: the speed of the utilities of src/Utils.cc (see utils_bench.cc)
add_executable(utils_bench utils_bench.cc)
target_link_libraries(utils_bench PRIVATE ecpack::simple)
target_compile_options(utils_bench PRIVATE ${ECPACK_SIMPLE_OPT_FLAGS})
target_compile_definitions(utils_bench PRIVATE NDEBUG)
