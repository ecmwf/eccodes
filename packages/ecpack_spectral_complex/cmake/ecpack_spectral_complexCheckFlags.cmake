# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# ecpack_spectral_complex_check_flags(<variable> [COMPILE <flag>...] [LINK <flag>...])
#
# Sets the cache variable <variable> to whether the C++ compiler accepts the flags: an empty program
# compiles with the COMPILE flags and links with the LINK flags (after CMAKE_REQUIRED_FLAGS and
# CMAKE_REQUIRED_LINK_OPTIONS), and the compiler does not report that it ignores an option (the
# messages that check_cxx_compiler_flag() of CMake looks for: icc, for example, only warns).
#
# Unlike check_cxx_compiler_flag() and check_linker_flag(), it counts such messages only if there are
# more of them than without the flags. icpc, for example, warns "option '-fdiagnostics-color=always'
# not supported" on every call where the environment adds that option: CMake then takes every flag
# for unsupported, and the build silently lost its floating-point options.

include(CMakeCheckCompilerFlagCommonPatterns)

function(ecpack_spectral_complex_check_flags variable)
  if(DEFINED ${variable})
    return()
  endif()
  cmake_parse_arguments(PARSE_ARGV 1 ARG "" "" "COMPILE;LINK")
  set(source "${CMAKE_BINARY_DIR}${CMAKE_FILES_DIRECTORY}/ecpack_spectral_complex_check_flags.cxx")
  file(WRITE "${source}" "int main() { return 0; }\n")
  separate_arguments(required UNIX_COMMAND "${CMAKE_REQUIRED_FLAGS}")

  # The messages about an ignored option (in English), as one regular expression
  check_compiler_flag_common_patterns(patterns)
  list(REMOVE_ITEM patterns FAIL_REGEX)
  string(JOIN "|" ignored ${patterns} "argument unused during compilation" "is valid for [^\n]* but not for C\\+\\+")
  string(REPLACE ".*" "[^\n]*" ignored "${ignored}")  # a message is one line (".*" of older CMake versions matches line ends)
  set(locale "$ENV{LC_ALL}")
  set(ENV{LC_ALL} C)

  try_compile(ECPACK_SPECTRAL_COMPLEX_FLAGS_COMPILE "${CMAKE_BINARY_DIR}" "${source}" COMPILE_DEFINITIONS ${required} ${ARG_COMPILE}
              LINK_OPTIONS ${CMAKE_REQUIRED_LINK_OPTIONS} ${ARG_LINK} OUTPUT_VARIABLE with)
  set(accepted "${ECPACK_SPECTRAL_COMPLEX_FLAGS_COMPILE}")
  if(accepted AND with MATCHES "${ignored}")
    try_compile(ECPACK_SPECTRAL_COMPLEX_FLAGS_COMPILE "${CMAKE_BINARY_DIR}" "${source}" COMPILE_DEFINITIONS ${required}
                LINK_OPTIONS ${CMAKE_REQUIRED_LINK_OPTIONS} OUTPUT_VARIABLE without)
    # The number of messages in each output (the removed characters are special in a list)
    foreach(output with without)
      string(REGEX REPLACE "[][;\\\\]" "" ${output} "${${output}}")
      string(REGEX MATCHALL "${ignored}" ${output} "${${output}}")
      list(LENGTH ${output} ${output})
    endforeach()
    if(with GREATER without)
      set(accepted FALSE)
    endif()
  endif()
  unset(ECPACK_SPECTRAL_COMPLEX_FLAGS_COMPILE CACHE)
  set(ENV{LC_ALL} ${locale})

  if(accepted)
    set(${variable} 1 CACHE INTERNAL "Test ${variable}")
    set(result Success)
  else()
    set(${variable} "" CACHE INTERNAL "Test ${variable}")
    set(result Failed)
  endif()
  if(NOT CMAKE_REQUIRED_QUIET)
    message(STATUS "Performing Test ${variable} - ${result}")
  endif()
endfunction()
