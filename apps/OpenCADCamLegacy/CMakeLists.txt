set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

file(GLOB_RECURSE OPENCAD_CAM_SOURCES CONFIGURE_DEPENDS
  "*.cpp" "*.h" "*.ui" "*.qrc"
)

add_executable(OpenCADCamLegacy ${OPENCAD_CAM_SOURCES})

# Qt (prefer Qt6, fallback Qt5)
find_package(Qt6 COMPONENTS Core Widgets QUIET)
if(Qt6_FOUND)
  set(OPENCADLEGACY_QT_CORE Qt6::Core)
  set(OPENCADLEGACY_QT_WIDGETS Qt6::Widgets)
else()
  find_package(Qt5 REQUIRED COMPONENTS Core Widgets)
  set(OPENCADLEGACY_QT_CORE Qt5::Core)
  set(OPENCADLEGACY_QT_WIDGETS Qt5::Widgets)
endif()

# Keep the legacy app name, but avoid the original XUXU* identifiers.
set_target_properties(OpenCADCamLegacy PROPERTIES OUTPUT_NAME "OpenCADCam")

target_include_directories(OpenCADCamLegacy
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/dxfSrc
)

target_link_libraries(OpenCADCamLegacy
  PRIVATE
    ${OPENCADLEGACY_QT_WIDGETS}
    ${OPENCADLEGACY_QT_CORE}
)

opencad_apply_common_options(OpenCADCamLegacy)

# Copy runtime data (materials etc.) next to the executable.
add_custom_command(TARGET OpenCADCamLegacy POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/ConfigFiles
          $<TARGET_FILE_DIR:OpenCADCamLegacy>/ConfigFiles
)
