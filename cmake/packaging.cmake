install(TARGETS liberoscroller RUNTIME DESTINATION .)

# vcpkg copies the DLLs the executable needs next to it at build time; ship those.
install(DIRECTORY "$<TARGET_FILE_DIR:liberoscroller>/" DESTINATION . FILES_MATCHING PATTERN "*.dll")

install(DIRECTORY "${PROJECT_SOURCE_DIR}/models" DESTINATION .)
install(FILES
    "${PROJECT_SOURCE_DIR}/config/settings.yml"
    "${PROJECT_SOURCE_DIR}/LICENSE"
    "${PROJECT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
    DESTINATION .
)

# The zip ships DLLs built by vcpkg, so it ships their licenses too.
file(GLOB copyright_files "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/*/copyright")
foreach(copyright IN LISTS copyright_files)
    get_filename_component(package_dir "${copyright}" DIRECTORY)
    get_filename_component(package "${package_dir}" NAME)
    if(NOT package MATCHES "^(vcpkg-.*|gtest)$")
        install(FILES "${copyright}" DESTINATION licenses RENAME "${package}.txt")
    endif()
endforeach()

# Bundle the Visual C++ runtime so the zip also runs on PCs without the redistributable.
set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
include(InstallRequiredSystemLibraries)

set(CPACK_PACKAGE_NAME LiberoScroller)
set(CPACK_PACKAGE_FILE_NAME "LiberoScroller-${PROJECT_VERSION}-win64")
set(CPACK_GENERATOR ZIP)
include(CPack)
