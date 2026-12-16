# Stands in for vcpkg's gtk3, which would be linked into the app. The desktop's
# own GTK is the one to use: it brings the user's fonts, theme and input methods,
# and every desktop has it. OpenCV finds it through pkg-config.
find_program(PKG_CONFIG pkg-config REQUIRED)
execute_process(COMMAND "${PKG_CONFIG}" --exists gtk+-3.0 RESULT_VARIABLE missing)
if(missing)
    message(FATAL_ERROR "GTK 3 is not installed for building. On Debian and Ubuntu: sudo apt install libgtk-3-dev")
endif()

set(VCPKG_POLICY_EMPTY_PACKAGE enabled)
