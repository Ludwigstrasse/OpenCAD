# OpenCADOptions.cmake
# Centralized compile/link hygiene for a commercial-grade baseline.

function(opencad_apply_common_options target)
  if (MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /Zc:__cplusplus)
    # Disable a few noisy warnings that are frequently triggered by external headers.
    target_compile_options(${target} PRIVATE /wd4251 /wd4275)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  target_compile_features(${target} PUBLIC cxx_std_20)

  if (OPENCAD_ENABLE_SANITIZERS)
    if (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU" AND CMAKE_BUILD_TYPE STREQUAL "Debug")
      target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
      target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
  endif()
endfunction()

function(opencad_apply_core_options target)
  opencad_apply_common_options(${target})

  if (OPENCAD_WARNINGS_AS_ERRORS)
    if (MSVC)
      target_compile_options(${target} PRIVATE /WX)
    else()
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()
