# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# ecpack_ccsds_bench: an overview of the speed of ecpack_ccsds (see ecpack_ccsds_bench.cc). With libaec (found by its
# header and library, or by libaec_DIR), libaec is measured as well.
find_package(Threads REQUIRED)
add_executable(ecpack_ccsds_bench ecpack_ccsds_bench.cc)
target_link_libraries(ecpack_ccsds_bench PRIVATE ecpack::ccsds Threads::Threads)
target_compile_options(ecpack_ccsds_bench PRIVATE ${ECPACK_CCSDS_OPT_FLAGS})
target_compile_definitions(ecpack_ccsds_bench PRIVATE NDEBUG)

find_path(ECPACK_CCSDS_BENCH_LIBAEC_INCLUDE_DIR libaec.h)
find_library(ECPACK_CCSDS_BENCH_LIBAEC_LIBRARY aec)
if(ECPACK_CCSDS_BENCH_LIBAEC_INCLUDE_DIR AND ECPACK_CCSDS_BENCH_LIBAEC_LIBRARY)
  target_include_directories(ecpack_ccsds_bench PRIVATE ${ECPACK_CCSDS_BENCH_LIBAEC_INCLUDE_DIR})
  target_link_libraries(ecpack_ccsds_bench PRIVATE ${ECPACK_CCSDS_BENCH_LIBAEC_LIBRARY})
  target_compile_definitions(ecpack_ccsds_bench PRIVATE ECPACK_CCSDS_BENCH_LIBAEC)
  message(STATUS "ecpack_ccsds: ecpack_ccsds_bench compares with libaec (${ECPACK_CCSDS_BENCH_LIBAEC_LIBRARY})")
endif()
