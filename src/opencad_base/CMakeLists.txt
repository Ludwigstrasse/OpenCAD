add_library(opencad_base)

target_sources(opencad_base
  PRIVATE
    src/Status.cpp
    src/Json.cpp
    src/Sha256.cpp
    src/Time.cpp

    src/platform/StdFileSystem.cpp
    src/platform/SystemClock.cpp
    src/platform/Hasher.cpp
)

target_include_directories(opencad_base
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(opencad_base
  PUBLIC
    OPENCAD_VERSION=\"${PROJECT_VERSION}\"
)

opencad_apply_core_options(opencad_base)

# Boost is optional for the base library, but enables better IDs/hashing in higher layers.
if(OPENCAD_USE_BOOST)
  find_package(Boost QUIET)
  if(Boost_FOUND)
    target_compile_definitions(opencad_base PUBLIC OPENCAD_HAS_BOOST=1)
    if(TARGET Boost::headers)
      target_link_libraries(opencad_base PUBLIC Boost::headers)
    elseif(Boost_INCLUDE_DIRS)
      target_include_directories(opencad_base PUBLIC ${Boost_INCLUDE_DIRS})
    endif()
  else()
    target_compile_definitions(opencad_base PUBLIC OPENCAD_HAS_BOOST=0)
  endif()
else()
  target_compile_definitions(opencad_base PUBLIC OPENCAD_HAS_BOOST=0)
endif()
