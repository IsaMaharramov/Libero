# The release downloads: the app, the files it reads and the licenses of the code
# it ships. Windows gets an installer as well as the zip.

if(APPLE)
    # The bundle holds the models, the font and the default settings.
    install(TARGETS liberoscroller BUNDLE DESTINATION .)
else()
    install(TARGETS liberoscroller RUNTIME DESTINATION .)
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/models" "${PROJECT_SOURCE_DIR}/fonts" DESTINATION .)
    install(FILES "${PROJECT_SOURCE_DIR}/config/settings.yml" DESTINATION .)
endif()
install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" "${PROJECT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md" DESTINATION .)

if(WIN32)
    # vcpkg copies the DLLs the executable needs next to it at build time; ship those.
    install(DIRECTORY "$<TARGET_FILE_DIR:liberoscroller>/" DESTINATION . FILES_MATCHING PATTERN "*.dll")

    # Bundle the Visual C++ runtime so the zip also runs on PCs without the redistributable.
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    include(InstallRequiredSystemLibraries)
endif()

# The download ships what vcpkg built, as DLLs on Windows and linked into the app
# elsewhere, so it ships their licenses too.
file(GLOB copyright_files "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/*/copyright")
foreach(copyright IN LISTS copyright_files)
    get_filename_component(package_dir "${copyright}" DIRECTORY)
    get_filename_component(package "${package_dir}" NAME)
    if(NOT package MATCHES "^(vcpkg-.*|gtest)$")
        install(FILES "${copyright}" DESTINATION licenses RENAME "${package}.txt")
    endif()
endforeach()

set(CPACK_PACKAGE_NAME LiberoScroller)
set(CPACK_PACKAGE_VENDOR "Isa Maharramov")
if(WIN32)
    set(CPACK_PACKAGE_FILE_NAME "LiberoScroller-${PROJECT_VERSION}-win64")
    set(CPACK_GENERATOR ZIP NSIS)
    include("${CMAKE_CURRENT_LIST_DIR}/installer.cmake")
elseif(APPLE)
    set(CPACK_PACKAGE_FILE_NAME "LiberoScroller-${PROJECT_VERSION}-macos-${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_GENERATOR ZIP)
    set(CPACK_PRE_BUILD_SCRIPTS "${CMAKE_CURRENT_LIST_DIR}/sign_bundle.cmake")
else()
    set(CPACK_PACKAGE_FILE_NAME "LiberoScroller-${PROJECT_VERSION}-linux-${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_GENERATOR TGZ)
endif()
include(CPack)
