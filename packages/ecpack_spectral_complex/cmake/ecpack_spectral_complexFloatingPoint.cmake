# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# Floating-point compiler options of ecpack_spectral_complex (see README.md, "Floating-point compiler options").
#
# Spectral complex packing scales floating-point values to integers and computes the packing parameters: the
# results must be rounded exactly as written (bit-identical on every compiler and CPU, and to the
# legacy ecCodes code), and the checks for NaN and infinite values must not be optimised away.
# Each option is a cache variable with the values ON (the default), AUTO and OFF.
# ON adds the option for every compiler that accepts it: where it is not needed it restates the
# default and changes nothing (measured: no cost), and the results do not depend on the probes and
# compiler lists of AUTO. AUTO enables an option only for the compilers that need it; OFF never.
#
# Measured performance impact of each option alone (AMD Zen 3; GCC 16, Clang 22, icx 2026.2;
# -O3, -march=native and -march=x86-64; 7 GRIB fields, 47.8 MiB, cold caches; differences within
# about +-3 % are measurement noise):
#
#   -fno-fast-math     packing and unpacking: none.
#                      Correctness: keeps the checks for NaN and infinity and exact rounding.
#                      AUTO: on for icx/icpx (IntelLLVM) and icc (Intel): their default floating-
#                      point model (-fp-model=fast) allows unsafe optimisations (in the attack
#                      tests, 1736 of 7103 cases changed). A -ffast-math in CMAKE_CXX_FLAGS is
#                      undone: the project's flags come after it on the command line. Without
#                      -fno-fast-math (OFF) configure warns and the tests fail. Flags that a
#                      consumer adds after the usage requirements cannot be seen at configure time.
#   -ffp-contract=off  packing and unpacking: none (+-3 %).
#                      Correctness: without it, compilers fuse (x * 10^D - R) * 2^-E into
#                      multiply-adds where the CPU has them, which round differently: the coded
#                      values would depend on the compiler and the CPU.
#                      AUTO: on if a probe compiled with the project flags fuses a * b - c. That is
#                      GCC (default -ffp-contract=fast), Clang >= 14 (default "on") and icx/icpx
#                      (fast and precise models) on CPUs with fused multiply-add: -march=native or
#                      -march=haswell and later on x86-64; always on AArch64, POWER and s390x. When
#                      cross-compiling (the probe cannot run): on for GCC, Clang and IntelLLVM.
#   -fno-trapping-math packing: GCC +2 to +5 %, unpacking unchanged; Clang and icx/icpx none
#                      (their default already). Performance only: GCC's default -ftrapping-math
#                      keeps it from vectorising the range checks of the values. Spectral complex packing does
#                      not use floating-point exception flags. AUTO: on for GCC.
#
# -fno-fast-math is also a link option (ECPACK_SPECTRAL_COMPLEX_FP_LINK_FLAGS): linking with -ffast-math (GCC, Clang:
# crtfastmath.o) or with icx/icpx sets the CPU to flush subnormal numbers to zero, which
# -fno-fast-math at compile time does not undo.
#
# After the flags are chosen, configure checks the floating-point behaviour with the flags of the build:
# the macros of -ffast-math / -ffinite-math-only, x87 arithmetic (FLT_EVAL_METHOD != 0: intermediate
# results in extended precision, e.g. -mfpmath=387; the results then may differ from legacy ecCodes by one
# code, no option fixes that, use SSE2) and, where the probe can run, the behaviour itself (NaN and
# infinity detected, no contraction, no reciprocal or reassociated arithmetic; this also catches
# -ffp-model=fast and -fno-honor-nans, which define no macro). It warns if one of them is not as required.
#
# Defines ECPACK_SPECTRAL_COMPLEX_FP_FLAGS (all enabled options, in this order: -fno-fast-math, -fno-trapping-math,
# -ffp-contract=off; Clang and icx reset the contraction with -fno-fast-math) and
# ECPACK_SPECTRAL_COMPLEX_FP_SAFETY_FLAGS (the options needed for correct results, for the usage requirements of
# ecpack::spectral_complex_headers and for code that does the same arithmetic).

include(${CMAKE_CURRENT_LIST_DIR}/ecpack_spectral_complexCheckFlags.cmake)
include(CheckCXXSourceCompiles)
include(CheckCXXSourceRuns)

set(ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH ON CACHE STRING "Compile with -fno-fast-math: ON (default), AUTO (icx/icpx, icc) or OFF")
set(ECPACK_SPECTRAL_COMPLEX_FP_CONTRACT_OFF ON CACHE STRING "Compile with -ffp-contract=off: ON (default), AUTO (compilers that fuse multiply-adds) or OFF")
set(ECPACK_SPECTRAL_COMPLEX_NO_TRAPPING_MATH ON CACHE STRING "Compile with -fno-trapping-math: ON (default), AUTO (GCC: faster) or OFF")
foreach(ecpack_spectral_complex_option ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH ECPACK_SPECTRAL_COMPLEX_FP_CONTRACT_OFF ECPACK_SPECTRAL_COMPLEX_NO_TRAPPING_MATH)
  set_property(CACHE ${ecpack_spectral_complex_option} PROPERTY STRINGS ON AUTO OFF)
  if(NOT ${ecpack_spectral_complex_option} MATCHES "^(AUTO|ON|OFF)$")
    message(FATAL_ERROR "${ecpack_spectral_complex_option} must be ON, AUTO or OFF (it is ${${ecpack_spectral_complex_option}})")
  endif()
endforeach()

# The compiler flags of each configuration (CMAKE_CXX_FLAGS_<CONFIG>: all configurations of a
# multi-configuration generator, else CMAKE_BUILD_TYPE), followed by the flags the project adds: the
# probes below compile with what the build compiles with (CMAKE_CXX_FLAGS are added by the checks)
function(ecpack_spectral_complex_configuration_flags out)
  if(CMAKE_CONFIGURATION_TYPES)
    set(configs ${CMAKE_CONFIGURATION_TYPES})
  else()
    set(configs "${CMAKE_BUILD_TYPE}")
  endif()
  set(result "")
  foreach(config IN LISTS configs)
    string(TOUPPER "${config}" upper)
    list(APPEND result "${CMAKE_CXX_FLAGS_${upper}}")
  endforeach()
  # No build type (or empty flags): one set of flags, so that the checks run once (an empty list would
  # skip them)
  if(NOT result)
    set(result " ")
  endif()
  set(${out} "${result}" PARENT_SCOPE)
endfunction()

# ecpack_spectral_complex_floating_point_flags(<arch flags>): sets ECPACK_SPECTRAL_COMPLEX_FP_FLAGS and ECPACK_SPECTRAL_COMPLEX_FP_SAFETY_FLAGS in the
# caller's scope; <arch flags> (e.g. -march=native) are used by the contraction probe
function(ecpack_spectral_complex_floating_point_flags)
  set(arch_flags ${ARGN})
  set(flags "")
  set(safety "")
  set(link_flags "")
  set(reasons "")

  # -fno-fast-math
  unset(reason)
  set(enable OFF)
  if(ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH STREQUAL "ON")
    set(enable ON)
  elseif(ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH STREQUAL "AUTO" AND CMAKE_CXX_COMPILER_ID MATCHES "^(IntelLLVM|Intel)$")
    set(enable ON)
    set(reason "-fno-fast-math (the default floating-point model of ${CMAKE_CXX_COMPILER_ID} is fast)")
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(IntelLLVM|Intel)$" AND NOT CMAKE_CXX_FLAGS MATCHES "-fp-model|-fno-fast-math")
    message(WARNING "ecpack_spectral_complex: ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH=OFF with ${CMAKE_CXX_COMPILER_ID}, whose default floating-point "
                    "model is fast (it defines no macro to check): the results may differ and the tests fail. "
                    "Configure with -DECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH=ON (the default) or AUTO.")
  endif()
  if(enable)
    ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_NO_FAST_MATH COMPILE -fno-fast-math)
    if(ECPACK_SPECTRAL_COMPLEX_HAVE_NO_FAST_MATH)
      list(APPEND flags -fno-fast-math)
      list(APPEND safety -fno-fast-math)
      if(DEFINED reason)
        list(APPEND reasons "${reason}")
      endif()
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Intel")
      # icc has no -fno-fast-math: its value-safe floating-point model (it also keeps icc from
      # flushing subnormal numbers to zero in main)
      ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_FP_MODEL_PRECISE COMPILE -fp-model=precise)
      if(ECPACK_SPECTRAL_COMPLEX_HAVE_FP_MODEL_PRECISE)
        list(APPEND flags -fp-model=precise)
        list(APPEND safety -fp-model=precise)
        if(DEFINED reason)
          list(APPEND reasons "${reason}: -fp-model=precise")
        endif()
      endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(NVHPC|PGI)$")
      # nvc++ has no -fno-fast-math: IEEE arithmetic (-Kieee; without it the vectorised pow and division
      # of the unpacking factors are off by a few ulps) and no flushing of subnormal numbers to zero
      # (-Mnoflushz; the -fast of the CMake Release flags flushes them)
      ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_KIEEE COMPILE -Kieee -Mnoflushz)
      if(ECPACK_SPECTRAL_COMPLEX_HAVE_KIEEE)
        list(APPEND flags -Kieee -Mnoflushz)
        list(APPEND safety -Kieee -Mnoflushz)
      endif()
    else()
      message(STATUS "ecpack_spectral_complex: the compiler does not accept -fno-fast-math: not added")
    endif()
    # Never silently: without such an option, these compilers compute other values
    if(NOT safety AND CMAKE_CXX_COMPILER_ID MATCHES "^(IntelLLVM|Intel)$" AND NOT CMAKE_CXX_FLAGS MATCHES "-fp-model|-fno-fast-math")
      message(FATAL_ERROR "ecpack_spectral_complex: ${CMAKE_CXX_COMPILER_ID}, whose default floating-point model is fast, accepts none "
                          "of the options that turn it off (-fno-fast-math; icc: -fp-model=precise): the results may differ "
                          "and the tests fail. Set a floating-point model in CMAKE_CXX_FLAGS (e.g. -fp-model=precise), or "
                          "configure with -DECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH=OFF to build without one.")
    endif()
    ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_LINKER_HAS_NO_FAST_MATH LINK -fno-fast-math)
    if(ECPACK_SPECTRAL_COMPLEX_LINKER_HAS_NO_FAST_MATH)
      set(link_flags -fno-fast-math)
    endif()
  endif()

  # -fno-trapping-math
  unset(reason)
  set(enable OFF)
  if(ECPACK_SPECTRAL_COMPLEX_NO_TRAPPING_MATH STREQUAL "ON")
    set(enable ON)
  elseif(ECPACK_SPECTRAL_COMPLEX_NO_TRAPPING_MATH STREQUAL "AUTO" AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(enable ON)
    set(reason "-fno-trapping-math (GCC vectorises the range checks only with it)")
  endif()
  if(enable)
    ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_NO_TRAPPING_MATH COMPILE -fno-trapping-math)
    if(ECPACK_SPECTRAL_COMPLEX_HAVE_NO_TRAPPING_MATH)
      list(APPEND flags -fno-trapping-math)
      if(DEFINED reason)
        list(APPEND reasons "${reason}")
      endif()
    else()
      message(STATUS "ecpack_spectral_complex: the compiler does not accept -fno-trapping-math: not added")
    endif()
  endif()

  # -ffp-contract=off: AUTO probes whether the compiler fuses a * b - c with the flags of the build
  unset(reason)
  set(enable OFF)
  ecpack_spectral_complex_configuration_flags(config_flags)
  if(ECPACK_SPECTRAL_COMPLEX_FP_CONTRACT_OFF STREQUAL "ON")
    set(enable ON)
  elseif(ECPACK_SPECTRAL_COMPLEX_FP_CONTRACT_OFF STREQUAL "AUTO")
    if(CMAKE_CROSSCOMPILING AND NOT CMAKE_CROSSCOMPILING_EMULATOR)
      if(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang|IntelLLVM)$")
        set(enable ON)
        set(reason "-ffp-contract=off (cross-compiling: ${CMAKE_CXX_COMPILER_ID} contracts by default where the target has fused multiply-add)")
      endif()
    else()
      # a * b rounds to 1 (2^-54 is lost); fused, a * b - c is -2^-54. The result is compared as a
      # bit pattern: with -ffast-math a floating-point comparison could be folded away.
      foreach(config_flag_set IN LISTS config_flags)
        string(MD5 key "${CMAKE_CXX_COMPILER} ${CMAKE_CXX_FLAGS} ${config_flag_set} ${arch_flags} ${flags}")
        set(CMAKE_REQUIRED_FLAGS "${config_flag_set} -O3 ${flags} ${arch_flags}")
        string(REPLACE ";" " " CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS}")
        set(CMAKE_REQUIRED_QUIET ON)
        check_cxx_source_runs("
          #include <cstdint>
          #include <cstring>
          volatile double a = 1.0 + 0x1p-27, b = 1.0 - 0x1p-27, c = 1.0;
          int main()
          {
              const double x = a, y = b, z = c;
              const double r = x * y - z;
              std::uint64_t bits = 0;
              std::memcpy(&bits, &r, sizeof(bits));
              return bits == 0 ? 0 : 1;
          }"
          ECPACK_SPECTRAL_COMPLEX_NOT_CONTRACTING_${key})
        if(NOT ECPACK_SPECTRAL_COMPLEX_NOT_CONTRACTING_${key})
          set(enable ON)
          set(reason "-ffp-contract=off (the compiler fuses multiply-adds with these flags)")
        endif()
      endforeach()
    endif()
  endif()
  if(enable)
    ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_FP_CONTRACT_OFF COMPILE -ffp-contract=off)
    if(ECPACK_SPECTRAL_COMPLEX_HAVE_FP_CONTRACT_OFF)
      list(APPEND flags -ffp-contract=off)
      list(APPEND safety -ffp-contract=off)
      if(DEFINED reason)
        list(APPEND reasons "${reason}")
      endif()
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Intel")
      # icc has no -ffp-contract=off: -no-fma (its -fp-model=precise still fuses multiply-adds)
      ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_NO_FMA COMPILE -no-fma)
      if(ECPACK_SPECTRAL_COMPLEX_HAVE_NO_FMA)
        list(APPEND flags -no-fma)
        list(APPEND safety -no-fma)
        if(DEFINED reason)
          list(APPEND reasons "${reason}: -no-fma")
        endif()
      endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(NVHPC|PGI)$")
      # nvc++: -Mnofma (it compiles for the host CPU, which may have fused multiply-add)
      ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_MNOFMA COMPILE -Mnofma)
      if(ECPACK_SPECTRAL_COMPLEX_HAVE_MNOFMA)
        list(APPEND flags -Mnofma)
        list(APPEND safety -Mnofma)
      endif()
    else()
      message(STATUS "ecpack_spectral_complex: the compiler does not accept -ffp-contract=off: not added")
    endif()
  endif()

  # A -ffast-math (or -ffinite-math-only) of the user that the flags above do not undo, with the flags
  # of the build (a later -O level undoes -Ofast, but not -ffast-math)
  foreach(config_flag_set IN LISTS config_flags)
    string(MD5 key "${CMAKE_CXX_COMPILER} ${CMAKE_CXX_FLAGS} ${config_flag_set} ${flags}")
    set(CMAKE_REQUIRED_FLAGS "${config_flag_set} -O3 ${flags}")
    string(REPLACE ";" " " CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS}")
    set(CMAKE_REQUIRED_QUIET ON)
    check_cxx_source_compiles("
      #if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
      #error fast math
      #endif
      int main() { return 0; }" ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH_IN_EFFECT_${key})
    if(NOT ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH_IN_EFFECT_${key})
      message(WARNING "ecpack_spectral_complex: the compiler flags (CMAKE_CXX_FLAGS: ${CMAKE_CXX_FLAGS}; of the configuration: "
                      "${config_flag_set}) enable -ffast-math or -ffinite-math-only. Spectral complex packing then cannot detect NaN "
                      "and infinite values and may round differently: the tests fail. Configure with "
                      "-DECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH=ON (the default; adds -fno-fast-math) or remove the option.")
      break()
    endif()

    # x87 arithmetic: intermediate results in extended precision (no option makes them identical)
    set(CMAKE_REQUIRED_FLAGS "${config_flag_set} -O3 ${flags} ${arch_flags}")
    string(REPLACE ";" " " CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS}")
    string(MD5 key "${CMAKE_CXX_COMPILER} ${CMAKE_CXX_FLAGS} ${config_flag_set} ${flags} ${arch_flags}")
    check_cxx_source_compiles("
      #if defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ > 0
      #error excess precision
      #endif
      int main() { return 0; }" ECPACK_SPECTRAL_COMPLEX_NO_EXCESS_PRECISION_${key})
    if(NOT ECPACK_SPECTRAL_COMPLEX_NO_EXCESS_PRECISION_${key})
      message(WARNING "ecpack_spectral_complex: with the compiler flags (CMAKE_CXX_FLAGS: ${CMAKE_CXX_FLAGS}; of the configuration: "
                      "${config_flag_set}) the arithmetic uses extended precision (FLT_EVAL_METHOD > 0, x87, e.g. -mfpmath=387): "
                      "the packed data may differ from legacy ecCodes by one code and the tests fail. Use SSE2 arithmetic "
                      "(-mfpmath=sse; the default on x86-64).")
      break()
    endif()

    # The behaviour itself (catches -ffp-model=fast, -fno-honor-nans, -freciprocal-math, ... which define no
    # macro), where the probe can run. Results are compared as bit patterns: comparisons of floating-point
    # values could be folded away.
    if(NOT CMAKE_CROSSCOMPILING OR CMAKE_CROSSCOMPILING_EMULATOR)
      set(CMAKE_REQUIRED_FLAGS "${config_flag_set} -O3 ${flags} ${arch_flags}")
      string(REPLACE ";" " " CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS}")
      string(MD5 key "${CMAKE_CXX_COMPILER} ${CMAKE_CXX_FLAGS} ${config_flag_set} ${flags} ${arch_flags}")
      check_cxx_source_runs("
        #include <cmath>
        #include <cstdint>
        #include <cstring>
        static std::uint64_t bits(double x) { std::uint64_t b = 0; std::memcpy(&b, &x, sizeof b); return b; }
        volatile double zero = 0.0, one = 1.0, seven = 7.0, a = 1.0 + 0x1p-27, b = 1.0 - 0x1p-27;
        int main()
        {
            int bad = 0;
            const double nan = zero / zero, inf = one / zero;
            if (!std::isnan(nan) || std::isfinite(nan)) bad |= 1;            // NaN detected
            if (!std::isinf(inf) || std::isfinite(inf)) bad |= 2;            // infinity detected
            const double x = a, y = b, c = one;
            if (bits(x * y - c) != 0) bad |= 4;                              // no contraction
            if (bits(seven / 3.0) != bits(7.0 / 3.0)) bad |= 8;              // no reciprocal arithmetic
            const double o = one;
            if (bits((o + 0x1p53) - 0x1p53) != 0) bad |= 16;                 // no reassociation
            return bad;
        }" ECPACK_SPECTRAL_COMPLEX_FP_BEHAVIOUR_${key})
      if(NOT ECPACK_SPECTRAL_COMPLEX_FP_BEHAVIOUR_${key})
        message(WARNING "ecpack_spectral_complex: with the compiler flags (CMAKE_CXX_FLAGS: ${CMAKE_CXX_FLAGS}; of the configuration: "
                        "${config_flag_set}; project: ${flags}) the floating-point arithmetic is not exact IEEE (NaN or infinity "
                        "not detected, contraction, reciprocal or reassociated arithmetic, e.g. -ffp-model=fast or "
                        "-fno-honor-nans): the packed data may differ from legacy ecCodes and the tests fail. Remove the option "
                        "or keep the ECPACK_SPECTRAL_COMPLEX_* floating-point options ON.")
        break()
      endif()
    endif()
  endforeach()

  if(reasons)
    string(REPLACE ";" ", " text "${reasons}")
    message(STATUS "ecpack_spectral_complex: floating-point options enabled automatically: ${text}")
  endif()
  message(STATUS "ecpack_spectral_complex: floating-point options: ${flags}")
  set(ECPACK_SPECTRAL_COMPLEX_FP_FLAGS ${flags} PARENT_SCOPE)
  set(ECPACK_SPECTRAL_COMPLEX_FP_SAFETY_FLAGS ${safety} PARENT_SCOPE)
  set(ECPACK_SPECTRAL_COMPLEX_FP_LINK_FLAGS ${link_flags} PARENT_SCOPE)
endfunction()
