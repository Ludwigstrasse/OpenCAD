add_subdirectory(opencad_base)
add_subdirectory(opencad_core)

if (OPENCAD_ENABLE_STORAGE)
  add_subdirectory(opencad_storage)
endif()

if (OPENCAD_ENABLE_VCS)
  if (NOT OPENCAD_ENABLE_STORAGE)
    message(FATAL_ERROR "OPENCAD_ENABLE_VCS requires OPENCAD_ENABLE_STORAGE")
  endif()
  add_subdirectory(opencad_vcs)
endif()
