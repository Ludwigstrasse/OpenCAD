add_library(opencad_vcs)

target_sources(opencad_vcs
  PRIVATE
    src/Repository.cpp
    src/Diff.cpp
)

target_include_directories(opencad_vcs
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(opencad_vcs
  PUBLIC
    opencad_base
    opencad_storage
    opencad_core
)

if(NOT OPENCAD_USE_JSONCPP)
  message(FATAL_ERROR "opencad_vcs requires OPENCAD_USE_JSONCPP=ON (JsonCpp) for commit/snapshot serialization")
endif()

find_package(jsoncpp CONFIG QUIET)
find_package(JsonCpp CONFIG QUIET)

set(_jsoncpp_target "")
if(TARGET jsoncpp_lib)
  set(_jsoncpp_target jsoncpp_lib)
elseif(TARGET JsonCpp::JsonCpp)
  set(_jsoncpp_target JsonCpp::JsonCpp)
elseif(TARGET jsoncpp_static)
  set(_jsoncpp_target jsoncpp_static)
endif()

if(NOT _jsoncpp_target)
  message(FATAL_ERROR "JsonCpp was not found. Install jsoncpp (e.g. via vcpkg) to build opencad_vcs.")
endif()

target_link_libraries(opencad_vcs PUBLIC ${_jsoncpp_target})

opencad_apply_common_options(opencad_vcs)
