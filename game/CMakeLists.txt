set(_berserk_port_args
  TITLE "Sword of the Berserk: Guts' Rage"
  OUTPUT_NAME berserk-recomp
  SOURCES
    ${PROJECT_SOURCE_DIR}/src/berserk.cpp
)

# Optional branding and frontend assets; guarded so configure remains valid before assets land.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
  list(APPEND _berserk_port_args ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/icon.ico")
  list(APPEND _berserk_port_args ICON_ICO "${CMAKE_CURRENT_SOURCE_DIR}/icon.ico")
endif()
if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/launcher")
  list(APPEND _berserk_port_args LAUNCHER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/launcher")
endif()

dreamcomp_add_port(berserk ${_berserk_port_args})
