set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

add_executable(OpenCADStudio
  main.cpp
  MainWindow.h
  MainWindow.cpp
)

if(NOT OPENCAD_ENABLE_STORAGE OR NOT OPENCAD_ENABLE_VCS)
  message(FATAL_ERROR "OpenCADStudio requires OPENCAD_ENABLE_STORAGE=ON and OPENCAD_ENABLE_VCS=ON. Disable OPENCAD_BUILD_STUDIO or enable these options.")
endif()

# Qt (prefer Qt6, fallback Qt5)
find_package(Qt6 COMPONENTS Core Widgets QUIET)
if(Qt6_FOUND)
  set(OPENCADSTUDIO_QT_CORE Qt6::Core)
  set(OPENCADSTUDIO_QT_WIDGETS Qt6::Widgets)
else()
  find_package(Qt5 REQUIRED COMPONENTS Core Widgets)
  set(OPENCADSTUDIO_QT_CORE Qt5::Core)
  set(OPENCADSTUDIO_QT_WIDGETS Qt5::Widgets)
endif()

target_link_libraries(OpenCADStudio
  PRIVATE
    ${OPENCADSTUDIO_QT_WIDGETS}
    ${OPENCADSTUDIO_QT_CORE}
    opencad_core
    opencad_storage
    opencad_vcs
)

target_include_directories(OpenCADStudio
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Convenience: set the produced binary name "OpenCAD" if you want a single main entry.
set_target_properties(OpenCADStudio PROPERTIES OUTPUT_NAME "OpenCAD")

opencad_apply_common_options(OpenCADStudio)
