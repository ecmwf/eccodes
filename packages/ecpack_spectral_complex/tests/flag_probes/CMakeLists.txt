# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# Test of the compiler flag probes (cmake/ecpack_spectral_complexCheckFlags.cmake): the test ecpack_spectral_complex_flag_probes
# configures this project with compiler.sh, which warns on every call about an option it does not
# support. icpc does that where the environment adds -fdiagnostics-color=always; CMake's
# check_cxx_compiler_flag() then takes every flag for unsupported, and the build silently lost its
# floating-point options.

cmake_minimum_required(VERSION 3.18)
project(ecpack_spectral_complex_flag_probes LANGUAGES CXX)
include(${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/ecpack_spectral_complexCheckFlags.cmake)

unset(ACCEPTED CACHE)  # probe again when the test is repeated
unset(REJECTED CACHE)
ecpack_spectral_complex_check_flags(ACCEPTED COMPILE -O1)
ecpack_spectral_complex_check_flags(REJECTED COMPILE -fecpack-no-such-option)
if(NOT ACCEPTED OR REJECTED)
  message(FATAL_ERROR "Probes with a compiler that warns about another option: "
                      "-O1 accepted: '${ACCEPTED}', -fecpack-no-such-option accepted: '${REJECTED}'")
endif()
