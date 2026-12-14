# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# Floating-point compiler options of ecpack_ccsds (see README.md, "Floating-point compiler options").
#
# ecpack_ccsds maps floating-point values to integer samples (GRIB CCSDS packing): the result must be
# rounded exactly as written (bit-identical on every compiler and CPU), and the checks for NaN and
# infinite values must not be optimised away. The integer coder itself does no floating-point
# arithmetic. Each option is a cache variable with the values ON (the default), AUTO and OFF.
# ON adds the option for every compiler that accepts it: where it is not needed it restates the
# default and changes nothing (measured: no cost), and the results do not depend on the probes and
# compiler lists of AUTO. AUTO enables an option only for the compilers that need it; OFF never.
#
# Measured performance impact of each option alone (AMD Zen 3; GCC 16, Clang 22, icx 2026.2;
# -O3, -march=native and -march=x86-64; 7 GRIB fields, 47.8 MiB, cold caches; differences within
# about +-3 % are measurement noise):
#
#   -fno-fast-math     integer samples: none. Doubles with a scaling: none.
#                      Correctness: keeps the checks for NaN and infinity and exact rounding.
#                      AUTO: on for icx/icpx (IntelLLVM) and icc (Intel): their default floating-
#                      point model (-fp-model=fast) allows unsafe optimisations (in the attack
#                      tests, 1736 of 7103 cases changed). A -ffast-math in CMAKE_CXX_FLAGS is not
#                      undone: configure warns, the tests fail; set ECPACK_CCSDS_NO_FAST_MATH=ON.
#   -ffp-contract=off  integer samples: none. Doubles with a scaling: none (+-3 %).
#                      Correctness: without it, compilers fuse (x * 10^D - R) * 2^-E into
#                      multiply-adds where the CPU has them, which round differently: the coded
#                      values would depend on the compiler and the CPU.
#                      AUTO: on if a probe compiled with the project flags fuses a * b - c. That is
#                      GCC (default -ffp-contract=fast), Clang >= 14 (default "on") and icx/icpx
#                      (fast and precise models) on CPUs with fused multiply-add: -march=native or
#                      -march=haswell and later on x86-64; always on AArch64, POWER and s390x. When
#                      cross-compiling (the probe cannot run): on for GCC, Clang and IntelLLVM.
#   -fno-trapping-math integer samples: none. Doubles with a scaling: GCC +12 to +21 % encoding,
#                      decoding unchanged; Clang and icx/icpx none (their default already).
#                      Performance only: GCC's default -ftrapping-math keeps it from vectorising
#                      the range checks of the values. ecpack_ccsds does not use floating-point exception
#                      flags. AUTO: on for GCC.
#
# -fno-fast-math is also a link option (ECPACK_CCSDS_FP_LINK_FLAGS): linking with -ffast-math (GCC, Clang:
# crtfastmath.o) or with icx/icpx sets the CPU to flush subnormal numbers to zero, which
# -fno-fast-math at compile time does not undo.
#
# Defines ECPACK_CCSDS_FP_FLAGS (all enabled options, in this order: -fno-fast-math, -fno-trapping-math,
# -ffp-contract=off; Clang and icx reset the contraction with -fno-fast-math) and
# ECPACK_CCSDS_FP_SAFETY_FLAGS (the options needed for correct results, for the usage requirements of
# ecpack::ccsds and for code that does the same arithmetic).

include(${CMAKE_CURRENT_LIST_DIR}/ecpack_ccsdsCheckFlags.cmake)
include(CheckCXXSourceCompiles)
include(CheckCXXSourceRuns)

set(ECPACK_CCSDS_NO_FAST_MATH ON CACHE STRING "Compile with -fno-fast-math: ON (default), AUTO (icx/icpx, icc) or OFF")
set(ECPACK_CCSDS_FP_CONTRACT_OFF ON CACHE STRING "Compile with -ffp-contract=off: ON (default), AUTO (compilers that fuse multiply-adds) or OFF")
set(ECPACK_CCSDS_NO_TRAPPING_MATH ON CACHE STRING "Compile with -fno-trapping-math: ON (default), AUTO (GCC: faster) or OFF")
foreach(ecpack_ccsds_option ECPACK_CCSDS_NO_FAST_MATH ECPACK_CCSDS_FP_CONTRACT_OFF ECPACK_CCSDS_NO_TRAPPING_MATH)
  set_property(CACHE ${ecpack_ccsds_option} PROPERTY STRINGS ON AUTO OFF)
  if(NOT ${ecpack_ccsds_option} MATCHES "^(AUTO|ON|OFF)$")
    message(FATAL_ERROR "${ecpack_ccsds_option} must be ON, AUTO or OFF (it is ${${ecpack_ccsds_option}})")
  endif()
endforeach()

# The compiler flags of each configuration (CMAKE_CXX_FLAGS_<CONFIG>: all configurations of a
# multi-configuration generator, else CMAKE_BUILD_TYPE), followed by the flags the project adds: the
# probes below compile with what the build compiles with (CMAKE_CXX_FLAGS are added by the checks)
function(ecpack_ccsds_configuration_flags out)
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
  set(${out} "${result}" PARENT_SCOPE)
endfunction()

# ecpack_ccsds_floating_point_flags(<arch flags>): sets ECPACK_CCSDS_FP_FLAGS and ECPACK_CCSDS_FP_SAFETY_FLAGS in the
# caller's scope; <arch flags> (e.g. -march=native) are used by the contraction probe
function(ecpack_ccsds_floating_point_flags)
  set(arch_flags ${ARGN})
  set(flags "")
  set(safety "")
  set(link_flags "")
  set(reasons "")

  # -fno-fast-math
  unset(reason)
  set(enable OFF)
  if(ECPACK_CCSDS_NO_FAST_MATH STREQUAL "ON")
    set(enable ON)
  elseif(ECPACK_CCSDS_NO_FAST_MATH STREQUAL "AUTO" AND CMAKE_CXX_COMPILER_ID MATCHES "^(IntelLLVM|Intel)$")
    set(enable ON)
    set(reason "-fno-fast-math (the default floating-point model of ${CMAKE_CXX_COMPILER_ID} is fast)")
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(IntelLLVM|Intel)$" AND NOT CMAKE_CXX_FLAGS MATCHES "-fp-model|-fno-fast-math")
    message(WARNING "ecpack_ccsds: ECPACK_CCSDS_NO_FAST_MATH=OFF with ${CMAKE_CXX_COMPILER_ID}, whose default floating-point "
                    "model is fast (it defines no macro to check): the results may differ and the tests fail. "
                    "Configure with -DECPACK_CCSDS_NO_FAST_MATH=ON (the default) or AUTO.")
  endif()
  if(enable)
    ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_NO_FAST_MATH COMPILE -fno-fast-math)
    if(ECPACK_CCSDS_HAVE_NO_FAST_MATH)
      list(APPEND flags -fno-fast-math)
      list(APPEND safety -fno-fast-math)
      if(DEFINED reason)
        list(APPEND reasons "${reason}")
      endif()
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Intel")
      # icc has no -fno-fast-math: its value-safe floating-point model (it also keeps icc from
      # flushing subnormal numbers to zero in main)
      ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_FP_MODEL_PRECISE COMPILE -fp-model=precise)
      if(ECPACK_CCSDS_HAVE_FP_MODEL_PRECISE)
        list(APPEND flags -fp-model=precise)
        list(APPEND safety -fp-model=precise)
        if(DEFINED reason)
          list(APPEND reasons "${reason}: -fp-model=precise")
        endif()
      endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(NVHPC|PGI)$")
      # nvc++ has no -fno-fast-math: IEEE arithmetic (-Kieee) and no flushing of subnormal numbers
      # to zero (-Mnoflushz; the -fast of the CMake Release flags flushes them)
      ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_KIEEE COMPILE -Kieee -Mnoflushz)
      if(ECPACK_CCSDS_HAVE_KIEEE)
        list(APPEND flags -Kieee -Mnoflushz)
        list(APPEND safety -Kieee -Mnoflushz)
      endif()
    else()
      message(STATUS "ecpack_ccsds: the compiler does not accept -fno-fast-math: not added")
    endif()
    # Never silently: without such an option, these compilers compute other values
    if(NOT safety AND CMAKE_CXX_COMPILER_ID MATCHES "^(IntelLLVM|Intel)$" AND NOT CMAKE_CXX_FLAGS MATCHES "-fp-model|-fno-fast-math")
      message(FATAL_ERROR "ecpack_ccsds: ${CMAKE_CXX_COMPILER_ID}, whose default floating-point model is fast, accepts none "
                          "of the options that turn it off (-fno-fast-math; icc: -fp-model=precise): the results may differ "
                          "and the tests fail. Set a floating-point model in CMAKE_CXX_FLAGS (e.g. -fp-model=precise), or "
                          "configure with -DECPACK_CCSDS_NO_FAST_MATH=OFF to build without one.")
    endif()
    ecpack_ccsds_check_flags(ECPACK_CCSDS_LINKER_HAS_NO_FAST_MATH LINK -fno-fast-math)
    if(ECPACK_CCSDS_LINKER_HAS_NO_FAST_MATH)
      set(link_flags -fno-fast-math)
    endif()
  endif()

  # -fno-trapping-math
  unset(reason)
  set(enable OFF)
  if(ECPACK_CCSDS_NO_TRAPPING_MATH STREQUAL "ON")
    set(enable ON)
  elseif(ECPACK_CCSDS_NO_TRAPPING_MATH STREQUAL "AUTO" AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(enable ON)
    set(reason "-fno-trapping-math (GCC vectorises the range checks only with it)")
  endif()
  if(enable)
    ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_NO_TRAPPING_MATH COMPILE -fno-trapping-math)
    if(ECPACK_CCSDS_HAVE_NO_TRAPPING_MATH)
      list(APPEND flags -fno-trapping-math)
      if(DEFINED reason)
        list(APPEND reasons "${reason}")
      endif()
    else()
      message(STATUS "ecpack_ccsds: the compiler does not accept -fno-trapping-math: not added")
    endif()
  endif()

  # -ffp-contract=off: AUTO probes whether the compiler fuses a * b - c with the flags of the build
  unset(reason)
  set(enable OFF)
  ecpack_ccsds_configuration_flags(config_flags)
  if(ECPACK_CCSDS_FP_CONTRACT_OFF STREQUAL "ON")
    set(enable ON)
  elseif(ECPACK_CCSDS_FP_CONTRACT_OFF STREQUAL "AUTO")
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
          ECPACK_CCSDS_NOT_CONTRACTING_${key})
        if(NOT ECPACK_CCSDS_NOT_CONTRACTING_${key})
          set(enable ON)
          set(reason "-ffp-contract=off (the compiler fuses multiply-adds with these flags)")
        endif()
      endforeach()
    endif()
  endif()
  if(enable)
    ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_FP_CONTRACT_OFF COMPILE -ffp-contract=off)
    if(ECPACK_CCSDS_HAVE_FP_CONTRACT_OFF)
      list(APPEND flags -ffp-contract=off)
      list(APPEND safety -ffp-contract=off)
      if(DEFINED reason)
        list(APPEND reasons "${reason}")
      endif()
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Intel")
      # icc has no -ffp-contract=off: -no-fma (its -fp-model=precise still fuses multiply-adds)
      ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_NO_FMA COMPILE -no-fma)
      if(ECPACK_CCSDS_HAVE_NO_FMA)
        list(APPEND flags -no-fma)
        list(APPEND safety -no-fma)
        if(DEFINED reason)
          list(APPEND reasons "${reason}: -no-fma")
        endif()
      endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(NVHPC|PGI)$")
      # nvc++: -Mnofma (it compiles for the host CPU, which may have fused multiply-add)
      ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_MNOFMA COMPILE -Mnofma)
      if(ECPACK_CCSDS_HAVE_MNOFMA)
        list(APPEND flags -Mnofma)
        list(APPEND safety -Mnofma)
      endif()
    else()
      message(STATUS "ecpack_ccsds: the compiler does not accept -ffp-contract=off: not added")
    endif()
  endif()

  # nvc++ before 24.11 vectorises the widening of unsigned 32-bit integers to 64 bits with a sign
  # extension (sums of samples above 2^31 are wrong): -Mnovect, after the optimisation level, if a probe
  # compiled with the flags of the build sees it
  if(CMAKE_CXX_COMPILER_ID MATCHES "^(NVHPC|PGI)$" AND NOT CMAKE_CROSSCOMPILING)
    foreach(config_flag_set IN LISTS config_flags)
      string(MD5 key "${CMAKE_CXX_COMPILER} ${CMAKE_CXX_FLAGS} ${config_flag_set} ${arch_flags} ${flags}")
      set(CMAKE_REQUIRED_FLAGS "${config_flag_set} -O3 ${flags} ${arch_flags}")
      string(REPLACE ";" " " CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS}")
      set(CMAKE_REQUIRED_QUIET ON)
      check_cxx_source_runs("
        #include <cstdint>
        volatile std::uint32_t init = 0xFFFFFFFFu;
        std::uint64_t sum(const std::uint32_t* v, int n)
        {
            std::uint64_t s = 0;
            for (int j = 0; j < n; ++j) {
                s += v[j];
            }
            return s;
        }
        int main()
        {
            std::uint32_t v[64];
            for (auto& x : v) {
                x = init;
            }
            return sum(v, 64) == 64 * std::uint64_t{ 0xFFFFFFFFu } ? 0 : 1;
        }"
        ECPACK_CCSDS_WIDENS_UNSIGNED_${key})
      if(NOT ECPACK_CCSDS_WIDENS_UNSIGNED_${key})
        list(APPEND flags -Mnovect)
        list(APPEND safety -Mnovect)
        list(APPEND reasons "-Mnovect (the vectoriser of this nvc++ sign-extends unsigned integers)")
        break()
      endif()
    endforeach()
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
      int main() { return 0; }" ECPACK_CCSDS_NO_FAST_MATH_IN_EFFECT_${key})
    if(NOT ECPACK_CCSDS_NO_FAST_MATH_IN_EFFECT_${key})
      message(WARNING "ecpack_ccsds: the compiler flags (CMAKE_CXX_FLAGS: ${CMAKE_CXX_FLAGS}; of the configuration: "
                      "${config_flag_set}) enable -ffast-math or -ffinite-math-only. ecpack_ccsds then cannot detect NaN "
                      "and infinite values and may round differently: the tests fail. Configure with "
                      "-DECPACK_CCSDS_NO_FAST_MATH=ON (the default; adds -fno-fast-math) or remove the option.")
      break()
    endif()
  endforeach()

  if(reasons)
    string(REPLACE ";" ", " text "${reasons}")
    message(STATUS "ecpack_ccsds: floating-point options enabled automatically: ${text}")
  endif()
  message(STATUS "ecpack_ccsds: floating-point options: ${flags}")
  set(ECPACK_CCSDS_FP_FLAGS ${flags} PARENT_SCOPE)
  set(ECPACK_CCSDS_FP_SAFETY_FLAGS ${safety} PARENT_SCOPE)
  set(ECPACK_CCSDS_FP_LINK_FLAGS ${link_flags} PARENT_SCOPE)
endfunction()
