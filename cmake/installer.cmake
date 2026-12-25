# The Windows installer, made with NSIS. It puts the app in Program Files, where
# the app keeps its settings in AppData instead, and adds it to the Start menu.

# Fixed, without the version, so that each release finds and replaces the last.
set(CPACK_PACKAGE_INSTALL_DIRECTORY LiberoScroller)
set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY LiberoScroller)
set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")

# The macros of installer.nsh close the app and remove the last version before the files
# are copied, and open the app again afterwards. NSIS finds the file only with
# backslashes, which CPack keeps, like the quotes, when it is told to be verbatim.
set(CPACK_VERBATIM_VARIABLES ON)
cmake_path(NATIVE_PATH CMAKE_CURRENT_LIST_DIR cmake_dir)
set(CPACK_NSIS_DEFINES "!include \"${cmake_dir}\\installer.nsh\"")
set(CPACK_NSIS_EXTRA_PREINSTALL_COMMANDS "!insertmacro RemoveLastVersion")
set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "!insertmacro ReopenApp")
set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "!insertmacro CloseApp \"$INSTDIR\"")

set(CPACK_PACKAGE_EXECUTABLES liberoscroller LiberoScroller)
set(CPACK_NSIS_EXECUTABLES_DIRECTORY .)
set(CPACK_NSIS_INSTALLED_ICON_NAME liberoscroller.exe)
set(CPACK_NSIS_MUI_ICON "${PROJECT_SOURCE_DIR}/src/platform/liberoscroller.ico")
set(CPACK_NSIS_MUI_UNIICON "${PROJECT_SOURCE_DIR}/src/platform/liberoscroller.ico")
set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com/IsaMaharramov/Libero")
set(CPACK_NSIS_HELP_LINK "https://github.com/IsaMaharramov/Libero/issues")
