cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED SNMPB_PACKAGE_ROOT)
    message(FATAL_ERROR "SNMPB_PACKAGE_ROOT must name an installed release tree")
endif()

cmake_path(ABSOLUTE_PATH SNMPB_PACKAGE_ROOT NORMALIZE OUTPUT_VARIABLE root)

set(required_files
    "share/snmpb/licenses/SnmpB/COPYING"
    "share/snmpb/licenses/libsmi/COPYING"
    "share/snmpb/licenses/LibTomCrypt/LICENSE"
    "share/snmpb/licenses/SNMP++/LICENSE"
    "share/snmpb/licenses/Qt/LGPL-3.0.txt"
    "share/snmpb/licenses/Qt/GPL-3.0.txt"
    "share/snmpb/licenses/icons/open-iconic/LICENSE.txt"
    "share/snmpb/licenses/icons/devicons/LICENSE.txt"
    "share/snmpb/licenses/icons/feathericons/LICENSE.txt"
    "share/snmpb/licenses/icons/ionicons/LICENSE.txt"
    "share/snmpb/licenses/icons/deemakdakshina/COPYING"
    "portable-package-readme.txt"
    "release-candidate-validation.md"
    "release-notes.md"
    "getting-started.md"
    "share/snmpb/help/index.html"
    "share/snmpb/help/help.css"
    "share/snmpb/help/getting-started.html"
    "share/snmpb/help/mibs.html"
    "share/snmpb/help/operations.html"
    "share/snmpb/help/reference.html"
    "share/snmpb/help/troubleshooting.html"
    "security.md"
    "settings-schema.md"
    "maintenance-five-validation.md"
    "query-macros-milestone-1.md"
    "query-macros-milestone-2.md"
    "query-macros-milestone-3.md"
    "query-macros-milestone-4.md"
    "credential-protection-design.md"
    "release-readiness-validation.md"
    "recovery-checkpoint-2026-11-28.md"
    "manual-real-device-acceptance.md"
    "third-party-dependencies.md"
    "NOTICE.md"
)

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    list(APPEND required_files
        "bin/mib-navigator.exe"
        "bin/qt.conf"
        "bin/mibs/SNMPv2-MIB"
        "bin/pibs/COPS-PR-SPPI"
        "plugins/platforms/qwindows.dll"
        "plugins/platforms/qoffscreen.dll"
        "bin/Qt6Core.dll"
        "bin/Qt6Gui.dll"
        "bin/Qt6Widgets.dll"
        "bin/Qt6Svg.dll"
        "share/snmpb/licenses/ICU/ICU-73.2-LICENSE.txt"
    )
    set(mib_root "bin")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    list(APPEND required_files
        "MIB Navigator.app/Contents/MacOS/MIB Navigator"
        "MIB Navigator.app/Contents/Resources/mibs/SNMPv2-MIB"
        "MIB Navigator.app/Contents/Resources/pibs/COPS-PR-SPPI"
        "MIB Navigator.app/Contents/Frameworks/QtCore.framework"
        "MIB Navigator.app/Contents/PlugIns/platforms/libqcocoa.dylib"
        "MIB Navigator.app/Contents/PlugIns/platforms/libqoffscreen.dylib"
        "MIB Navigator.app/Contents/Resources/qt.conf"
        "MIB Navigator.app/Contents/Resources/NOTICE.md"
        "MIB Navigator.app/Contents/Resources/licenses/Qt/LGPL-3.0.txt"
        "MIB Navigator.app/Contents/Resources/licenses/icons/deemakdakshina/COPYING"
    )
    set(mib_root "MIB Navigator.app/Contents/Resources")
else()
    list(APPEND required_files
        "bin/mib-navigator"
        "share/snmpb/mibs/SNMPv2-MIB"
        "share/snmpb/pibs/COPS-PR-SPPI"
    )
    set(mib_root "share/snmpb")
endif()

# Native Windows packages use the MSVC Qt kit. These are imported by the
# application and Qt Core/Gui; a runner's global runtime must not hide omissions.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows" OR SNMPB_REQUIRE_MSVC_RUNTIME)
    list(APPEND required_files
        "bin/msvcp140.dll"
        "bin/msvcp140_1.dll"
        "bin/msvcp140_2.dll"
        "bin/vcruntime140.dll"
        "bin/vcruntime140_1.dll"
    )
endif()

# The archives that bundle Qt (Windows, macOS) must also carry Qt's own licence inventories.
# (SNMPB_REQUIRE_QT_INVENTORIES forces the rule on any host; the policy test uses it.)
if(SNMPB_REQUIRE_QT_INVENTORIES OR CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows" OR CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    foreach(qt_module IN ITEMS qtbase qtsvg)
        file(GLOB qt_inventories "${root}/share/snmpb/licenses/Qt/${qt_module}-*.spdx")
        if(NOT qt_inventories)
            message(FATAL_ERROR "A Qt-bundling release must include the Qt licence inventories for ${qt_module} (share/snmpb/licenses/Qt/${qt_module}-*.spdx)")
        endif()
    endforeach()
    # The third-party notices must be for the same Qt version as the inventories. The
    # macOS application is also distributed on its own, so it carries its own copy.
    set(qt_licence_dirs "share/snmpb/licenses/Qt")
    if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
        list(APPEND qt_licence_dirs "MIB Navigator.app/Contents/Resources/licenses/Qt")
    endif()
    file(GLOB qt_inventories RELATIVE "${root}/share/snmpb/licenses/Qt"
        "${root}/share/snmpb/licenses/Qt/qtbase-*.spdx")
    foreach(inventory IN LISTS qt_inventories)
        string(REGEX REPLACE "^qtbase-(.*)\\.spdx$" "\\1" qt_version "${inventory}")
        string(REGEX REPLACE "\\.source$" "" qt_version "${qt_version}")
        foreach(directory IN LISTS qt_licence_dirs)
            list(APPEND required_files "${directory}/Qt-${qt_version}-third-party-notices.txt")
        endforeach()
    endforeach()
endif()

foreach(relative_path IN LISTS required_files)
    if(NOT EXISTS "${root}/${relative_path}")
        message(FATAL_ERROR "Required release file is missing: ${relative_path}")
    endif()
endforeach()

# The installed guides travel together. Check their local links against the
# package rather than the source tree, where an omitted guide would still exist.
file(GLOB packaged_guides "${root}/*.md")
foreach(guide IN LISTS packaged_guides)
    file(READ "${guide}" guide_text)
    # Consume links individually: a MATCHALL result contains unmatched ']'
    # characters, which prevent CMake lists from separating adjacent matches.
    while(guide_text MATCHES "\\]\\(([^)]+)\\)")
        set(target "${CMAKE_MATCH_1}")
        string(FIND "${guide_text}" "${CMAKE_MATCH_0}" link_start)
        string(LENGTH "${CMAKE_MATCH_0}" link_length)
        math(EXPR link_end "${link_start} + ${link_length}")
        string(SUBSTRING "${guide_text}" ${link_end} -1 guide_text)
        if(target MATCHES "^[A-Za-z][A-Za-z0-9+.-]*:" OR target MATCHES "^#")
            continue()
        endif()
        string(REGEX REPLACE "#.*$" "" target "${target}")
        if(NOT target STREQUAL "" AND NOT EXISTS "${root}/${target}")
            get_filename_component(guide_name "${guide}" NAME)
            message(FATAL_ERROR "Packaged Markdown link target is missing: ${guide_name} -> ${target}")
        endif()
    endwhile()
endforeach()

file(GLOB_RECURSE packaged_entries RELATIVE "${root}" "${root}/*")
set(private_names
    agents.conf device-tree.conf profile-metadata.conf graphs.conf
    credential-identities.conf credential-identities.conf.v2.json community-credentials.conf
    credential-bindings.conf credentials.vault usm_users.conf log.conf SnmpB.ini
    boot_counter.conf smi.conf watches-v1.json watches-v1.json.lock
    query-macros-v1.json query-macros-v1.json.lock
    profiles-v1.json profile-folders-v1.json dependency-index-v1.json
)
list(TRANSFORM private_names TOLOWER)
foreach(relative_path IN LISTS packaged_entries)
    get_filename_component(name "${relative_path}" NAME)
    string(TOLOWER "${name}" lower_name)
    if(lower_name IN_LIST private_names OR lower_name MATCHES "^mib-navigator-.*\\.log$")
        message(FATAL_ERROR "Private runtime configuration was packaged: ${relative_path}")
    endif()
    if(relative_path MATCHES "(^|/)(CMakeFiles|_CPack_Packages)(/|$)" OR
       relative_path MATCHES "(CMakeCache\\.txt|\\.(obj|pdb|ilk|exp|lib))$")
        message(FATAL_ERROR "Build/development artifact was packaged: ${relative_path}")
    endif()
    if(relative_path MATCHES "(^|/)Qt6[^/]*d\\.dll$")
        message(FATAL_ERROR "Debug Qt runtime was packaged: ${relative_path}")
    endif()
    if(relative_path MATCHES "(^|/)[Oo][Pp][Ee][Nn][Gg][Ll]32[Ss][Ww]\\.dll$")
        message(FATAL_ERROR "Unneeded Mesa OpenGL runtime was packaged: ${relative_path}")
    endif()
    if(relative_path MATCHES "(^|/)(lib)?qwt[^/]*\\.(dll|dylib|so)(\\.[0-9]+)*$")
        message(FATAL_ERROR "Unexpected dynamically linked Qwt runtime: ${relative_path}")
    endif()
endforeach()

file(GLOB mib_files "${root}/${mib_root}/mibs/*")
file(GLOB pib_files "${root}/${mib_root}/pibs/*")
list(LENGTH mib_files mib_count)
list(LENGTH pib_files pib_count)
if(mib_count LESS 1 OR pib_count LESS 1)
    message(FATAL_ERROR "Bundled MIB/PIB directories are empty")
endif()

message(STATUS "Verified release tree: ${root}")
message(STATUS "Bundled modules: ${mib_count} MIBs, ${pib_count} PIBs")
