add_library(opencad_core)

target_sources(opencad_core
  PRIVATE
    src/Document.cpp
    src/DocumentObject.cpp
    src/Feature.cpp
    src/Regen.cpp
    src/BoxFeature.cpp
    src/Ids.cpp
)

target_include_directories(opencad_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(opencad_core
  PUBLIC
    opencad_base
)

opencad_apply_core_options(opencad_core)
