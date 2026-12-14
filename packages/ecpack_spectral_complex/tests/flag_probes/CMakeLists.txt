# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# Test of the compiler flag probes: the test ecpack_spectral_complex_flag_probes
# configures this project with compiler.sh, which warns on every call about an option it does not
# support. icpc does that where the environment adds -fdiagnostics-color=always; CMake's
# check_cxx_compiler_flag() then takes every flag for unsupported, and the build silently lost its
# floating-point options.

cmake_minimum_required(VERSION 3.18)
project(ecpack_spectral_complex_flag_probes LANGUAGES CXX)
include(CheckCXXCompilerFlag)

unset(ACCEPTED CACHE)  # probe again when the test is repeated
unset(REJECTED CACHE)
check_cxx_compiler_flag(-O1 ACCEPTED)
check_cxx_compiler_flag(-fecpack-no-such-option REJECTED)
if(NOT ACCEPTED OR REJECTED)
  message(FATAL_ERROR "Probes with a compiler that warns about another option: "
                      "-O1 accepted: '${ACCEPTED}', -fecpack-no-such-option accepted: '${REJECTED}'")
endif()
