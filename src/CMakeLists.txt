add_library(libero_core STATIC
    core/auto_scroll.cpp
    core/controller.cpp
    core/eye_aspect_ratio.cpp
    core/eye_level.cpp
    core/eye_recording.cpp
    core/eye_state.cpp
    core/face_search.cpp
    core/frame_rate.cpp
    core/key_press.cpp
    core/language.cpp
    core/lighting.cpp
    core/setting_keys.cpp
    core/settings.cpp
    core/settings_menu.cpp
    core/settings_watcher.cpp
    core/settings_writer.cpp
    core/wink_counter.cpp
    core/wink_setup.cpp
    core/translations/azerbaijani.cpp
    core/translations/french.cpp
    core/translations/russian.cpp
    core/translations/turkish.cpp
)
target_include_directories(libero_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(libero_core
    PUBLIC opencv_core
    PRIVATE libero_options
)

add_executable(liberoscroller
    app/main.cpp
    app/app.cpp
    app/app_commands.cpp
    app/app_settings.cpp
    app/camera.cpp
    app/face_tracker.cpp
    app/keys.cpp
    app/painter.cpp
    app/preview.cpp
    app/preview_text.cpp
    app/text_font.cpp
)
find_package(Freetype REQUIRED)
target_link_libraries(liberoscroller PRIVATE
    libero_core
    libero_options
    Freetype::Freetype
    opencv_imgproc
    opencv_objdetect
    opencv_dnn
    opencv_videoio
    opencv_highgui
)

if(WIN32)
    configure_file(platform/version.rc.in version.rc @ONLY)
    target_sources(liberoscroller PRIVATE
        platform/platform_win32.cpp
        platform/settings_dialog_win32.cpp
        platform/settings_fields_win32.cpp
        platform/window_win32.cpp
        platform/settings_dialog.rc
        platform/liberoscroller.manifest
        "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
    )
    # A GUI program, so no console window opens next to the preview. It keeps the
    # standard main() as its entry point.
    set_target_properties(liberoscroller PROPERTIES WIN32_EXECUTABLE ON)
    target_link_options(liberoscroller PRIVATE /ENTRY:mainCRTStartup)
    target_compile_definitions(liberoscroller PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(liberoscroller PRIVATE user32 advapi32 dwmapi shell32 ole32)
elseif(APPLE)
    target_sources(liberoscroller PRIVATE
        platform/autostart.cpp
        platform/key_codes_macos.cpp
        platform/platform_macos.cpp
        platform/platform_posix.cpp
        platform/liberoscroller.icns
    )
    target_link_libraries(liberoscroller PRIVATE
        "-framework ApplicationServices"
        "-framework Carbon"
        "-framework CoreFoundation"
    )
    # An app bundle, which gives the app its name and icon, and the reason it asks
    # for the camera.
    set_target_properties(liberoscroller PROPERTIES
        MACOSX_BUNDLE ON
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/platform/Info.plist.in"
        OUTPUT_NAME LiberoScroller
    )
    # macOS reads icons only in its own format. liberoscroller.icns holds the
    # images of liberoscroller.ico.
    set_source_files_properties(platform/liberoscroller.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
else()
    target_sources(liberoscroller PRIVATE
        platform/autostart.cpp
        platform/key_codes_linux.cpp
        platform/platform_linux.cpp
        platform/platform_posix.cpp
    )
    # The desktop's GTK, which OpenCV shows its windows with, keeps the preview on top,
    # shows errors and finds the keys of letters, with X11 telling the layout in use.
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0 x11)
    target_link_libraries(liberoscroller PRIVATE PkgConfig::GTK3)
endif()

# The models, the font and the default settings go next to the executable, or into the
# Resources of the macOS bundle.
if(APPLE)
    set(resource_dir "$<TARGET_BUNDLE_CONTENT_DIR:liberoscroller>/Resources")
else()
    set(resource_dir "$<TARGET_FILE_DIR:liberoscroller>")
endif()
add_custom_command(TARGET liberoscroller POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different "${PROJECT_SOURCE_DIR}/models" "${resource_dir}/models"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different "${PROJECT_SOURCE_DIR}/fonts" "${resource_dir}/fonts"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${PROJECT_SOURCE_DIR}/config/settings.yml" "${resource_dir}/settings.yml"
    VERBATIM
)
