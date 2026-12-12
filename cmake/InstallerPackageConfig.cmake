# Select a system prefix only for Debian packages; portable archives remain relocatable.
if(CPACK_GENERATOR STREQUAL "DEB")
    set(CPACK_PACKAGING_INSTALL_PREFIX "/opt/mib-navigator")
    set(CPACK_PRE_BUILD_SCRIPTS "${CMAKE_CURRENT_LIST_DIR}/PrepareDebPackage.cmake")
elseif(CPACK_GENERATOR STREQUAL "DragNDrop")
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
endif()
