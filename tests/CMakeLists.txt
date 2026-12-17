find_package(GTest CONFIG REQUIRED)

add_executable(libero_tests
    auto_scroll_test.cpp
    autostart_test.cpp
    controller_test.cpp
    eye_aspect_ratio_test.cpp
    eye_state_test.cpp
    face_search_test.cpp
    frame_rate_test.cpp
    keys_test.cpp
    lighting_test.cpp
    opencv_build_test.cpp
    preview_text_test.cpp
    settings_menu_test.cpp
    settings_test.cpp
    settings_watcher_test.cpp
    settings_writer_test.cpp
    wink_counter_test.cpp
    wink_setup_test.cpp
    # What the preview says, the keys it reads and the files that start the app
    # at sign-in are plain logic, so they are tested along with the core.
    "${PROJECT_SOURCE_DIR}/src/app/keys.cpp"
    "${PROJECT_SOURCE_DIR}/src/app/preview_text.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/autostart.cpp"
)
target_compile_definitions(libero_tests PRIVATE
    LIBERO_SETTINGS_FILE="${PROJECT_SOURCE_DIR}/config/settings.yml"
    LIBERO_MODEL_DIR="${PROJECT_SOURCE_DIR}/models"
)
target_link_libraries(libero_tests PRIVATE
    libero_core
    libero_options
    opencv_dnn
    opencv_highgui
    opencv_videoio
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(libero_tests DISCOVERY_MODE PRE_TEST)
