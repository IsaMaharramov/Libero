add_library(libero_core STATIC
    core/auto_scroll.cpp
    core/controller.cpp
    core/eye_aspect_ratio.cpp
    core/eye_state.cpp
    core/face_search.cpp
    core/frame_rate.cpp
    core/setting_keys.cpp
    core/settings.cpp
    core/settings_watcher.cpp
    core/settings_writer.cpp
    core/wink_counter.cpp
    core/wink_setup.cpp
)
target_include_directories(libero_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(libero_core
    PUBLIC opencv_core
    PRIVATE libero_options
)

configure_file(platform/version.rc.in version.rc @ONLY)

# A Windows GUI program, so no console window opens next to the preview. It keeps
# the standard main() as its entry point.
add_executable(liberoscroller WIN32
    app/main.cpp
    app/app.cpp
    app/camera.cpp
    app/face_tracker.cpp
    app/painter.cpp
    app/preview.cpp
    app/preview_text.cpp
    platform/platform_win32.cpp
    platform/settings_dialog_win32.cpp
    platform/settings_fields_win32.cpp
    platform/settings_dialog.rc
    platform/liberoscroller.manifest
    "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
)
target_compile_definitions(liberoscroller PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_options(liberoscroller PRIVATE /ENTRY:mainCRTStartup)
target_link_libraries(liberoscroller PRIVATE
    libero_core
    libero_options
    opencv_imgproc
    opencv_objdetect
    opencv_videoio
    opencv_highgui
    opencv_face
    user32
)

add_custom_command(TARGET liberoscroller POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different
            "${PROJECT_SOURCE_DIR}/models" "$<TARGET_FILE_DIR:liberoscroller>/models"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${PROJECT_SOURCE_DIR}/config/settings.yml" "$<TARGET_FILE_DIR:liberoscroller>"
    VERBATIM
)
