# CPack runs this once the files of the macOS download are together. Linking
# signed the executable alone; signing the bundle seals its resources as well,
# without which macOS calls a downloaded app damaged. The signature is ad hoc, as
# the project has no Apple developer certificate.
set(bundle "${CPACK_TEMPORARY_INSTALL_DIRECTORY}/LiberoScroller.app")
if(NOT IS_DIRECTORY "${bundle}")
    message(FATAL_ERROR "There is no app bundle to sign at ${bundle}")
endif()
execute_process(COMMAND codesign --force --sign - "${bundle}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND codesign --verify --strict "${bundle}" COMMAND_ERROR_IS_FATAL ANY)
