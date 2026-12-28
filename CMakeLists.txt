cmake_minimum_required(VERSION 3.22)

# The version and release label come from one file; see cmake/ReleaseLabel.cmake.
include(cmake/ReleaseLabel.cmake)

project(SnmpBNext
    VERSION ${SNMPB_BASE_VERSION}
    LANGUAGES C CXX
)

configure_file(
    cmake/snmpb_version.h.in
    generated/snmpb_version.h
    @ONLY
)

find_package(Git QUIET)
add_custom_target(snmpb_build_identity
    COMMAND ${CMAKE_COMMAND}
        "-DSNMPB_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
        "-DSNMPB_BUILD_INFO=${PROJECT_BINARY_DIR}/generated/snmpb_build_info.h"
        "-DSNMPB_GIT=${GIT_EXECUTABLE}"
        -P "${PROJECT_SOURCE_DIR}/cmake/GenerateBuildIdentity.cmake"
    BYPRODUCTS "${PROJECT_BINARY_DIR}/generated/snmpb_build_info.h"
    COMMENT "Recording MIB Navigator build identity"
    VERBATIM
)

include(CTest)
set(SNMPB_TEST_TIMEOUT_SCALE 1 CACHE STRING "Multiplier for deterministic workflow deadlines (e.g. 3 for ASAN)")
include(cmake/SnmpbTestTimeout.cmake)
if(BUILD_TESTING)
    add_test(NAME snmpb.release-tree-policy
        COMMAND ${CMAKE_COMMAND}
            "-DSNMPB_FIXTURE_DIR=${PROJECT_BINARY_DIR}/release-tree-policy-fixture"
            -P "${PROJECT_SOURCE_DIR}/cmake/VerifyReleaseTree_test.cmake")
endif()
include(GNUInstallDirs)

# Discover redistributable DLLs from the configured Visual Studio toolchain.
# windeployqt cannot find them when installation runs outside a VS shell.
if(MSVC)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
    set(CMAKE_INSTALL_DEBUG_LIBRARIES FALSE)
    set(CMAKE_INSTALL_DEBUG_LIBRARIES_ONLY FALSE)
    include(InstallRequiredSystemLibraries)
    if(NOT CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
        message(FATAL_ERROR "The configured MSVC toolchain has no redistributable runtime DLLs")
    endif()
    install(PROGRAMS ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}
        DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Widgets Network Svg)
option(SNMPB_BUNDLE_LINUX_QT "Bundle Qt for a Linux installer" OFF)
# Optional: only the loopback SNMP test scenario needs Python.
find_package(Python3 COMPONENTS Interpreter QUIET)

message(STATUS "Qt version: ${Qt6_VERSION}")
message(STATUS "MIB Navigator Qt/CMake environment configured successfully")

if(WIN32)
    # windows.h defines min/max macros that break std::min/std::max and numeric_limits.
    add_compile_definitions(NOMINMAX)
endif()

add_subdirectory(libsmi)
add_subdirectory(libtomcrypt)
add_subdirectory(snmp++)
add_subdirectory(app)

set(SNMPB_LICENSE_INSTALL_DIR "${CMAKE_INSTALL_DATADIR}/snmpb/licenses")
install(FILES license.txt
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/SnmpB"
    RENAME COPYING
)
install(FILES libsmi/COPYING
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/libsmi"
)
install(FILES libtomcrypt/LICENSE
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/LibTomCrypt"
)
install(FILES snmp++/LICENSE
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/SNMP++"
)
install(FILES app/icons/open-iconic/LICENSE.txt
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/icons/open-iconic")
install(FILES app/icons/devicons/LICENSE.txt
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/icons/devicons")
install(FILES app/icons/feathericons/LICENSE.txt
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/icons/feathericons")
install(FILES app/icons/ionicons/LICENSE.txt
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/icons/ionicons")
install(FILES app/icons/deemakdakshina/COPYING
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/icons/deemakdakshina")
install(FILES NOTICE.md DESTINATION .)
# Qt is distributed under the LGPL-3.0 (with the GPL-3.0 it builds on). The texts ship with
# every archive so the licence terms travel with the binaries; NOTICE.md explains how Qt is
# linked and where its source is.
install(FILES licenses/LGPL-3.0.txt licenses/GPL-3.0.txt
    DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/Qt")
# Windows packages carry ICU's forwarding DLL; the Linux installer carries ICU itself.
if(WIN32 OR (UNIX AND NOT APPLE AND SNMPB_BUNDLE_LINUX_QT))
    install(FILES licenses/ICU-73.2-LICENSE.txt
        DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/ICU")
endif()
install(FILES
    docs/portable-package-readme.txt
    docs/getting-started.md
    docs/installing.md
    docs/release-candidate-validation.md
    docs/release-notes.md
    docs/security.md
    docs/settings-schema.md
    docs/maintenance-five-validation.md
    docs/query-macros-milestone-1.md
    docs/query-macros-milestone-2.md
    docs/query-macros-milestone-3.md
    docs/query-macros-milestone-4.md
    docs/credential-protection-design.md
    docs/release-readiness-validation.md
    docs/recovery-checkpoint-2026-11-28.md
    docs/manual-real-device-acceptance.md
    docs/third-party-dependencies.md
    docs/mib-library-v1.md
    DESTINATION .
)
install(DIRECTORY docs/help/
    DESTINATION "${CMAKE_INSTALL_DATADIR}/snmpb/help"
)
if(APPLE)
    # The app must retain offline help after it is dragged out of the disk image.
    install(DIRECTORY docs/help/ DESTINATION "MIB Navigator.app/Contents/Resources/help")
    install(FILES NOTICE.md DESTINATION "MIB Navigator.app/Contents/Resources")
    install(FILES license.txt DESTINATION "MIB Navigator.app/Contents/Resources/licenses/SnmpB" RENAME COPYING)
    install(FILES licenses/LGPL-3.0.txt licenses/GPL-3.0.txt
        DESTINATION "MIB Navigator.app/Contents/Resources/licenses/Qt")
    install(FILES libsmi/COPYING DESTINATION "MIB Navigator.app/Contents/Resources/licenses/libsmi")
    install(FILES libtomcrypt/LICENSE DESTINATION "MIB Navigator.app/Contents/Resources/licenses/LibTomCrypt")
    install(FILES snmp++/LICENSE DESTINATION "MIB Navigator.app/Contents/Resources/licenses/SNMP++")
    foreach(icon_set open-iconic devicons feathericons ionicons)
        install(FILES "app/icons/${icon_set}/LICENSE.txt"
            DESTINATION "MIB Navigator.app/Contents/Resources/licenses/icons/${icon_set}")
    endforeach()
    install(FILES app/icons/deemakdakshina/COPYING
        DESTINATION "MIB Navigator.app/Contents/Resources/licenses/icons/deemakdakshina")
endif()

# Qt binary SDKs provide machine-readable module license inventories. Stage
# the inventories for runtime modules when the SDK supplies them, without
# encoding a developer-specific Qt installation path.
# The Qt installation prefix comes from the Qt6 package location (<prefix>/lib/cmake/Qt6),
# which is the same on every platform; the library path differs (macOS frameworks sit three
# directories deeper), so it is not used.
get_filename_component(SNMPB_QT_PREFIX "${Qt6_DIR}/../../.." ABSOLUTE)
file(GLOB SNMPB_QT_LICENSE_INVENTORIES
    "${SNMPB_QT_PREFIX}/sbom/qtbase-*.spdx"
    "${SNMPB_QT_PREFIX}/sbom/qtbase-*.spdx.json"
    "${SNMPB_QT_PREFIX}/sbom/qtsvg-*.spdx"
    "${SNMPB_QT_PREFIX}/sbom/qtsvg-*.spdx.json"
    "${SNMPB_QT_PREFIX}/sbom/qtwayland-*.spdx"
    "${SNMPB_QT_PREFIX}/sbom/qtwayland-*.spdx.json"
)
if(SNMPB_QT_LICENSE_INVENTORIES)
    install(FILES ${SNMPB_QT_LICENSE_INVENTORIES}
        DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/Qt"
    )
    if(APPLE)
        install(FILES ${SNMPB_QT_LICENSE_INVENTORIES}
            DESTINATION "MIB Navigator.app/Contents/Resources/licenses/Qt")
    endif()
else()
    message(STATUS "No Qt licence inventories (SPDX) found under ${SNMPB_QT_PREFIX}/sbom")
endif()

# The inventories name Qt's third-party components but omit some licence texts. The notices
# file supplies them and belongs to one exact Qt version, so a different Qt never ships it;
# cmake/VerifyReleaseTree.cmake then rejects a package that bundles Qt without its notices.
set(SNMPB_QT_NOTICES "licenses/Qt-${Qt6_VERSION}-third-party-notices.txt")
if(EXISTS "${PROJECT_SOURCE_DIR}/${SNMPB_QT_NOTICES}")
    install(FILES "${SNMPB_QT_NOTICES}" DESTINATION "${SNMPB_LICENSE_INSTALL_DIR}/Qt")
    if(APPLE)
        install(FILES "${SNMPB_QT_NOTICES}"
            DESTINATION "MIB Navigator.app/Contents/Resources/licenses/Qt")
    endif()
elseif(WIN32 OR APPLE OR SNMPB_BUNDLE_LINUX_QT)
    message(WARNING "${SNMPB_QT_NOTICES} is missing. Packages that bundle Qt ${Qt6_VERSION} "
        "need it before release; run tools/generate_qt_notices.py.")
endif()

if(WIN32)
    set(CPACK_GENERATOR ZIP NSIS)
    set(CPACK_PACKAGE_FILE_NAME
        "MIB-Navigator-${SNMPB_RELEASE_LABEL}-windows-x64")
elseif(APPLE)
    set(CPACK_GENERATOR TGZ DragNDrop)
    set(CPACK_PACKAGE_FILE_NAME
        "MIB-Navigator-${SNMPB_RELEASE_LABEL}-macos-${CMAKE_SYSTEM_PROCESSOR}")
else()
    if(SNMPB_BUNDLE_LINUX_QT)
        set(CPACK_GENERATOR DEB)
    else()
        set(CPACK_GENERATOR TGZ)
    endif()
    set(CPACK_PACKAGE_FILE_NAME
        "MIB-Navigator-${SNMPB_RELEASE_LABEL}-linux-${CMAKE_SYSTEM_PROCESSOR}")
endif()
set(CPACK_PACKAGE_NAME "MIB Navigator")
set(CPACK_PACKAGE_VENDOR "MIB Navigator contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Cross-platform graphical SNMP and MIB browser")
set(CPACK_PACKAGE_VERSION "${SNMPB_RELEASE_LABEL}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "MIB Navigator")
set(CPACK_PACKAGE_EXECUTABLES "mib-navigator;MIB Navigator")
set(CPACK_NSIS_EXECUTABLES_DIRECTORY "bin")
set(CPACK_NSIS_DISPLAY_NAME "MIB Navigator")
set(CPACK_NSIS_MODIFY_PATH OFF)
set(CPACK_DMG_VOLUME_NAME "MIB Navigator ${SNMPB_RELEASE_LABEL}")
set(CPACK_DEBIAN_PACKAGE_NAME "mib-navigator")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "MIB Navigator contributors")
set(CPACK_DEBIAN_PACKAGE_SECTION "net")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_PROJECT_CONFIG_FILE "${PROJECT_SOURCE_DIR}/cmake/InstallerPackageConfig.cmake")
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/license.txt")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
