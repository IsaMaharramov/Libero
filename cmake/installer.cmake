# The Windows installer, made with NSIS. It puts the app in Program Files, where
# the app keeps its settings in AppData instead, and adds it to the Start menu.

# Fixed, without the version, so that each release finds and replaces the last.
set(CPACK_PACKAGE_INSTALL_DIRECTORY LiberoScroller)
set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY LiberoScroller)
set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)

set(CPACK_PACKAGE_EXECUTABLES liberoscroller LiberoScroller)
set(CPACK_NSIS_EXECUTABLES_DIRECTORY .)
set(CPACK_NSIS_INSTALLED_ICON_NAME liberoscroller.exe)
set(CPACK_NSIS_MUI_ICON "${PROJECT_SOURCE_DIR}/src/platform/liberoscroller.ico")
set(CPACK_NSIS_MUI_UNIICON "${PROJECT_SOURCE_DIR}/src/platform/liberoscroller.ico")
set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com/IsaMaharramov/Libero")
set(CPACK_NSIS_HELP_LINK "https://github.com/IsaMaharramov/Libero/issues")
