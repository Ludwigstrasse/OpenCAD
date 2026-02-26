add_library(opencad_storage)

target_sources(opencad_storage
  PRIVATE
    src/DocumentIO.cpp
)

target_include_directories(opencad_storage
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(opencad_storage
  PUBLIC
    opencad_base
    opencad_core
)

if(OPENCAD_USE_JSONCPP)
  # Prefer JsonCpp for robust parsing + deterministic output.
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
    message(FATAL_ERROR "OPENCAD_USE_JSONCPP=ON but JsonCpp was not found. Install jsoncpp (e.g. via vcpkg) or set OPENCAD_USE_JSONCPP=OFF.")
  endif()

  target_sources(opencad_storage PRIVATE src/JsonCppDocumentCodec.cpp)
  target_link_libraries(opencad_storage PUBLIC ${_jsoncpp_target})
  target_compile_definitions(opencad_storage PUBLIC OPENCAD_HAS_JSONCPP=1)
else()
  target_sources(opencad_storage PRIVATE src/DocumentJsonCodec.cpp)
  target_compile_definitions(opencad_storage PUBLIC OPENCAD_HAS_JSONCPP=0)
endif()

opencad_apply_common_options(opencad_storage)
