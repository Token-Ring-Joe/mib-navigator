cmake_minimum_required(VERSION 3.22)
if(NOT DEFINED SNMPB_FIXTURE_DIR)
    message(FATAL_ERROR "SNMPB_FIXTURE_DIR must be an isolated test directory")
endif()
set(verifier "${CMAKE_CURRENT_LIST_DIR}/VerifyReleaseTree.cmake")
# These are deliberately inert placeholders. This test exercises the packaging
# policy; actual executable/deployment validation runs against the installed tree.
file(STRINGS "${verifier}" quoted REGEX "^[ ]+\"[^\"]+\"$")
file(REMOVE_RECURSE "${SNMPB_FIXTURE_DIR}")
file(MAKE_DIRECTORY "${SNMPB_FIXTURE_DIR}")
foreach(token IN LISTS quoted)
    string(STRIP "${token}" token)
    string(REGEX REPLACE "^\"|\"$" "" path "${token}")
    if(path MATCHES "^(share/snmpb/|bin/|plugins/|MIB Navigator\\.app/)" OR
       path MATCHES "^(portable-package-readme\\.txt|.*\\.md)$")
        if(path MATCHES "[$]" OR path MATCHES "[*]")
            continue()
        endif()
        get_filename_component(parent "${SNMPB_FIXTURE_DIR}/${path}" DIRECTORY)
        file(MAKE_DIRECTORY "${parent}")
        file(WRITE "${SNMPB_FIXTURE_DIR}/${path}" "inert fixture")
    endif()
endforeach()
# The Qt licence inventories are required by a glob, which the scrape above cannot see.
file(MAKE_DIRECTORY "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/Qt")
file(WRITE "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/Qt/qtbase-fixture.spdx" "inert fixture")
file(WRITE "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/Qt/qtsvg-fixture.spdx" "inert fixture")
set(qt_notices "share/snmpb/licenses/Qt/Qt-fixture-third-party-notices.txt")
file(WRITE "${SNMPB_FIXTURE_DIR}/${qt_notices}" "inert fixture")
file(MAKE_DIRECTORY "${SNMPB_FIXTURE_DIR}/MIB Navigator.app/Contents/Resources/licenses/Qt")
file(WRITE "${SNMPB_FIXTURE_DIR}/MIB Navigator.app/Contents/Resources/licenses/Qt/Qt-fixture-third-party-notices.txt" "inert fixture")
function(check_policy expected)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}"
        -P "${verifier}" RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(expected STREQUAL "clean")
        if(NOT result EQUAL 0)
            message(FATAL_ERROR "Clean fixture rejected: ${out}${err}")
        endif()
    elseif(result EQUAL 0 OR NOT "${err}" MATCHES "Private runtime configuration was packaged")
        message(FATAL_ERROR "Private fixture was not rejected: ${out}${err}")
    endif()
endfunction()
check_policy(clean)
foreach(name IN ITEMS credential-identities.conf.v2.json CREDENTIAL-IDENTITIES.CONF.V2.JSON
        credentials.vault CREDENTIALS.VAULT
        watches-v1.json watches-v1.json.lock query-macros-v1.json QUERY-MACROS-V1.JSON.LOCK profiles-v1.json profile-folders-v1.json
        dependency-index-v1.json MIB-Navigator-fixture.log)
    file(MAKE_DIRECTORY "${SNMPB_FIXTURE_DIR}/nested")
    file(WRITE "${SNMPB_FIXTURE_DIR}/nested/${name}" "private fixture")
    check_policy(private)
    file(REMOVE "${SNMPB_FIXTURE_DIR}/nested/${name}")
endforeach()
check_policy(clean)

# Qt's MSVC build imports these DLLs even when they exist on the CI runner.
# Exercise the Windows runtime rule on every host, independent of system DLLs.
foreach(name IN ITEMS msvcp140.dll msvcp140_1.dll msvcp140_2.dll vcruntime140.dll vcruntime140_1.dll)
    file(REMOVE "${SNMPB_FIXTURE_DIR}/bin/${name}")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}"
        -DSNMPB_REQUIRE_MSVC_RUNTIME=ON -P "${verifier}"
        RESULT_VARIABLE runtime_result OUTPUT_VARIABLE runtime_out ERROR_VARIABLE runtime_err)
    if(runtime_result EQUAL 0 OR NOT "${runtime_err}" MATCHES "Required release file is missing")
        message(FATAL_ERROR "A tree without an MSVC runtime dependency was accepted: ${runtime_out}${runtime_err}")
    endif()
    file(WRITE "${SNMPB_FIXTURE_DIR}/bin/${name}" "inert fixture")
endforeach()

# The icon attribution and the unneeded Mesa DLL are checked on every host.
set(attribution "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/icons/deemakdakshina/COPYING")
file(REMOVE "${attribution}")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}"
    -P "${verifier}" RESULT_VARIABLE icon_result OUTPUT_VARIABLE icon_out ERROR_VARIABLE icon_err)
if(icon_result EQUAL 0 OR NOT "${icon_err}" MATCHES "Required release file is missing")
    message(FATAL_ERROR "A tree without the icon attribution was accepted: ${icon_out}${icon_err}")
endif()
file(WRITE "${attribution}" "inert fixture")
file(WRITE "${SNMPB_FIXTURE_DIR}/bin/opengl32sw.dll" "inert fixture")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}"
    -P "${verifier}" RESULT_VARIABLE mesa_result OUTPUT_VARIABLE mesa_out ERROR_VARIABLE mesa_err)
if(mesa_result EQUAL 0 OR NOT "${mesa_err}" MATCHES "Unneeded Mesa OpenGL runtime")
    message(FATAL_ERROR "A tree with Mesa's OpenGL DLL was accepted: ${mesa_out}${mesa_err}")
endif()
file(REMOVE "${SNMPB_FIXTURE_DIR}/bin/opengl32sw.dll")
check_policy(clean)

# A guide can link to another packaged file, an anchor, or an external URL.
# Missing local targets must fail even when they are not in required_files.
file(MAKE_DIRECTORY "${SNMPB_FIXTURE_DIR}/notes")
file(WRITE "${SNMPB_FIXTURE_DIR}/notes/detail.md" "# Detail\n")
file(WRITE "${SNMPB_FIXTURE_DIR}/notes/second.md" "# Another detail\n")
file(WRITE "${SNMPB_FIXTURE_DIR}/getting-started.md"
    "[Details](notes/detail.md#detail) [Here](#local) [Web](https://example.invalid/guide) [More](notes/second.md)\n")
check_policy(clean)
file(REMOVE "${SNMPB_FIXTURE_DIR}/notes/second.md")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}"
    -P "${verifier}" RESULT_VARIABLE link_result OUTPUT_VARIABLE link_out ERROR_VARIABLE link_err)
if(link_result EQUAL 0 OR NOT "${link_err}" MATCHES "Packaged Markdown link target is missing")
    message(FATAL_ERROR "A guide with a missing local target was accepted: ${link_out}${link_err}")
endif()
file(WRITE "${SNMPB_FIXTURE_DIR}/getting-started.md" "inert fixture")

# The Qt-inventory rule, forced on so every host checks it: present passes, missing is rejected.
execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}" -DSNMPB_REQUIRE_QT_INVENTORIES=ON
    -P "${verifier}" RESULT_VARIABLE with_result OUTPUT_VARIABLE with_out ERROR_VARIABLE with_err)
if(NOT with_result EQUAL 0)
    message(FATAL_ERROR "A tree with Qt inventories was rejected: ${with_out}${with_err}")
endif()
# Notices for another Qt version do not count.
file(RENAME "${SNMPB_FIXTURE_DIR}/${qt_notices}" "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/Qt/Qt-other-third-party-notices.txt")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}" -DSNMPB_REQUIRE_QT_INVENTORIES=ON
    -P "${verifier}" RESULT_VARIABLE notices_result OUTPUT_VARIABLE notices_out ERROR_VARIABLE notices_err)
if(notices_result EQUAL 0 OR NOT "${notices_err}" MATCHES "Qt-fixture-third-party-notices")
    message(FATAL_ERROR "A tree without matching Qt notices was accepted: ${notices_out}${notices_err}")
endif()
file(RENAME "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/Qt/Qt-other-third-party-notices.txt" "${SNMPB_FIXTURE_DIR}/${qt_notices}")
file(REMOVE "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/Qt/qtsvg-fixture.spdx")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}" -DSNMPB_REQUIRE_QT_INVENTORIES=ON
    -P "${verifier}" RESULT_VARIABLE svg_result OUTPUT_VARIABLE svg_out ERROR_VARIABLE svg_err)
if(svg_result EQUAL 0 OR NOT "${svg_err}" MATCHES "Qt licence inventories")
    message(FATAL_ERROR "A tree without QtSvg inventories was accepted: ${svg_out}${svg_err}")
endif()
file(WRITE "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/Qt/qtsvg-fixture.spdx" "inert fixture")
file(GLOB inventories "${SNMPB_FIXTURE_DIR}/share/snmpb/licenses/Qt/qtbase-*.spdx")
file(REMOVE ${inventories})
execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}" -DSNMPB_REQUIRE_QT_INVENTORIES=ON
    -P "${verifier}" RESULT_VARIABLE without_result OUTPUT_VARIABLE without_out ERROR_VARIABLE without_err)
if(without_result EQUAL 0 OR NOT "${without_err}" MATCHES "Qt licence inventories")
    message(FATAL_ERROR "A tree without Qt inventories was accepted: ${without_out}${without_err}")
endif()
# Without the forced rule a Linux-style tree needs none.
execute_process(COMMAND "${CMAKE_COMMAND}" "-DSNMPB_PACKAGE_ROOT=${SNMPB_FIXTURE_DIR}"
    -P "${verifier}" RESULT_VARIABLE linux_result OUTPUT_VARIABLE linux_out ERROR_VARIABLE linux_err)
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" AND NOT linux_result EQUAL 0)
    message(FATAL_ERROR "A Linux tree without Qt inventories was rejected: ${linux_out}${linux_err}")
endif()
