include("${CMAKE_CURRENT_LIST_DIR}/SnmpbTestTimeout.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/SnmpbSmokeEnvironment.cmake")
snmpb_test_timeout(launch_timeout 45)
snmpb_test_timeout(failure_timeout 15)

if(NOT DEFINED SNMPB_EXECUTABLE OR
   NOT DEFINED SNMPB_QT_BIN_DIR OR
   NOT DEFINED SNMPB_RUNTIME_DATA_DIR OR
   NOT DEFINED SNMPB_SOURCE_DIR OR
   NOT DEFINED SNMPB_SMOKE_DIR)
    message(FATAL_ERROR "SNMPB launch smoke test arguments are incomplete")
endif()

# QSettings INI values interpret backslashes as escapes.  Normalize paths passed
# directly by Windows installer validation before writing the isolated settings.
file(TO_CMAKE_PATH "${SNMPB_SMOKE_DIR}" SNMPB_SMOKE_DIR)

snmpb_smoke_environment(smoke_environment smoke_path)

file(REMOVE_RECURSE "${SNMPB_SMOKE_DIR}")
set(settings_dir "${SNMPB_SMOKE_DIR}/snmpb.sourceforge.net")
set(library_root "${SNMPB_SMOKE_DIR}/MIB-Library")
file(MAKE_DIRECTORY "${settings_dir}")
file(MAKE_DIRECTORY "${library_root}/Standards")
file(MAKE_DIRECTORY "${library_root}/Unassigned" "${SNMPB_SMOKE_DIR}/editor")
file(WRITE "${library_root}/Unassigned/editor-dependency.txt"
    "SMOKE-EDITOR-DEPENDENCY-MIB DEFINITIONS ::= BEGIN\nIMPORTS enterprises FROM SNMPv2-SMI;\nsmokeEditorBranch OBJECT IDENTIFIER ::= { enterprises 64993 }\nEND\n")
set(editor_fixture "${SNMPB_SMOKE_DIR}/editor/outside-profile.mib")
file(WRITE "${editor_fixture}"
    "SMOKE-EDITOR-ROOT-MIB DEFINITIONS ::= BEGIN\nIMPORTS smokeEditorBranch FROM SMOKE-EDITOR-DEPENDENCY-MIB;\nsmokeEditorLeaf OBJECT IDENTIFIER ::= { smokeEditorBranch 1 }\nEND\n")
set(legacy_root "${SNMPB_SMOKE_DIR}/Legacy-only-MIBs")
file(MAKE_DIRECTORY "${legacy_root}")
file(WRITE "${legacy_root}/legacy-only.mib"
    "LEGACY-ONLY-MIB DEFINITIONS ::= BEGIN\nIMPORTS enterprises FROM SNMPv2-SMI;\nlegacyOnly OBJECT IDENTIFIER ::= { enterprises 900099 }\nEND\n")
file(WRITE "${settings_dir}/SnmpB.ini"
"[ui]\n"
"theme=dark\n"
"\n"
"[mib-library]\n"
"root=${library_root}\n"
"current-profile=builtin.standards-mib2\n"
"\n"
"[mibpaths]\n"
"1\\dir=${legacy_root}\n"
"size=1\n"
"\n"
"[mibpreloads]\n"
"1\\mib=SNMPv2-MIB\n"
"2\\mib=IF-MIB\n"
"size=2\n"
)

if(WIN32)
    get_filename_component(executable_dir "${SNMPB_EXECUTABLE}" DIRECTORY)
    get_filename_component(deployment_root "${executable_dir}" DIRECTORY)
    set(offscreen_plugin "${deployment_root}/plugins/platforms/qoffscreen.dll")
    if(EXISTS "${executable_dir}/qt.conf" AND NOT EXISTS "${offscreen_plugin}")
        message(FATAL_ERROR
            "Installed launch smoke requires the deployed Qt offscreen platform plugin: ${offscreen_plugin}")
    endif()
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env
        ${smoke_environment}
        "PATH=${smoke_path}"
        "${SNMPB_EXECUTABLE}"
        --launch-smoke-test "${SNMPB_SMOKE_DIR}"
        --smoke-macros
        --smoke-mib "${editor_fixture}"
    WORKING_DIRECTORY "${SNMPB_SMOKE_DIR}"
    RESULT_VARIABLE smoke_result
    OUTPUT_VARIABLE smoke_stdout
    ERROR_VARIABLE smoke_stderr
    TIMEOUT ${launch_timeout}
)

message(STATUS "SnmpB launch smoke stdout:\n${smoke_stdout}")
message(STATUS "SnmpB launch smoke stderr:\n${smoke_stderr}")

set(smoke_log "${SNMPB_SMOKE_DIR}/launch-smoke.log")
if(EXISTS "${smoke_log}")
    file(READ "${smoke_log}" smoke_details)
    message(STATUS "SnmpB launch smoke checks:\n${smoke_details}")
endif()

if(NOT smoke_result EQUAL 0)
    message(FATAL_ERROR "SnmpB launch smoke failed with exit code ${smoke_result}")
endif()
snmpb_check_packaged_qt_trace("${smoke_stdout}\n${smoke_stderr}")

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env
        ${smoke_environment}
        "PATH=${smoke_path}"
        "${SNMPB_EXECUTABLE}"
        --launch-smoke-test "${SNMPB_SMOKE_DIR}"
        --smoke-macros
        --smoke-mib "${editor_fixture}"
    WORKING_DIRECTORY "${SNMPB_SMOKE_DIR}"
    RESULT_VARIABLE reload_result
    OUTPUT_VARIABLE reload_stdout
    ERROR_VARIABLE reload_stderr
    TIMEOUT ${launch_timeout}
)
file(WRITE "${SNMPB_SMOKE_DIR}/restart-process.log" "${reload_stdout}\n${reload_stderr}")

if(NOT reload_result EQUAL 0)
    message(FATAL_ERROR "SnmpB persistence reload failed with exit code ${reload_result}:\n${reload_stdout}\n${reload_stderr}")
endif()
snmpb_check_packaged_qt_trace("${reload_stdout}\n${reload_stderr}")

set(expected_files
    "${SNMPB_SMOKE_DIR}/snmpb.sourceforge.net/SnmpB.ini"
    "${SNMPB_SMOKE_DIR}/snmpb.sourceforge.net/smi.conf"
    "${SNMPB_SMOKE_DIR}/snmpb.sourceforge.net/boot_counter.conf"
    "${SNMPB_SMOKE_DIR}/snmpb.sourceforge.net/log.conf"
)

foreach(expected_file IN LISTS expected_files)
    if(NOT EXISTS "${expected_file}")
        message(FATAL_ERROR "Expected isolated configuration file missing: ${expected_file}")
    endif()
endforeach()

# Saved Agent Profiles are retired. The application must neither create nor read agents.conf
# (a user's existing file is left alone), so a fresh configuration never contains one.
foreach(retired_file agents.conf device-tree.conf profile-metadata.conf credential-bindings.conf)
    if(EXISTS "${SNMPB_SMOKE_DIR}/snmpb.sourceforge.net/${retired_file}")
        message(FATAL_ERROR "A retired configuration file was created: ${retired_file}")
    endif()
endforeach()

file(READ "${settings_dir}/SnmpB.ini" saved_settings)
# The Library owns live paths; old settings are retained without writing bundled
# install folders back into the retired preference array.
string(FIND "${saved_settings}" "${legacy_root}" retained_legacy_path)
if(retained_legacy_path EQUAL -1)
    message(FATAL_ERROR "Retired legacy path settings were overwritten or discarded")
endif()
file(READ "${settings_dir}/smi.conf" parser_configuration)
foreach(folder IN ITEMS "${library_root}/Standards" "${library_root}/Unassigned")
    string(FIND "${parser_configuration}" "${folder}" library_path_index)
    if(library_path_index EQUAL -1)
        message(FATAL_ERROR "Startup parser configuration omits Library folder: ${folder}")
    endif()
endforeach()
string(FIND "${parser_configuration}" "${legacy_root}" active_legacy_path)
if(NOT active_legacy_path EQUAL -1)
    message(FATAL_ERROR "Retired legacy path still controls the startup parser")
endif()

# A stale configuration with both transports disabled must report failure without
# dereferencing a null SNMP session or deleting user configuration to retry.
set(failed_root "${SNMPB_SMOKE_DIR}/disabled-transports")
file(MAKE_DIRECTORY "${failed_root}/snmpb.sourceforge.net")
set(failed_settings "${failed_root}/snmpb.sourceforge.net/SnmpB.ini")
set(failed_smi "${failed_root}/snmpb.sourceforge.net/smi.conf")
set(settings_bytes "[network]\nenableipv4=false\nenableipv6=false\n[owner-data]\nmarker=preserve-this\n")
set(smi_bytes "# user parser configuration: preserve this exactly\n")
file(WRITE "${failed_settings}" "${settings_bytes}")
file(WRITE "${failed_smi}" "${smi_bytes}")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${smoke_environment}
    "PATH=${smoke_path}"
    "${SNMPB_EXECUTABLE}" --launch-smoke-test "${failed_root}" --smoke-network
    RESULT_VARIABLE failed_result OUTPUT_VARIABLE failed_stdout ERROR_VARIABLE failed_stderr TIMEOUT ${failure_timeout})
file(GLOB failed_logs "${failed_root}/state/logs/MIB-Navigator-*.log")
set(failed_diagnostics "")
foreach(path IN LISTS failed_logs)
    file(READ "${path}" diagnostic)
    string(APPEND failed_diagnostics "${diagnostic}")
endforeach()
if(NOT failed_result MATCHES "^-?[0-9]+$" OR failed_result EQUAL 0 OR
   NOT failed_diagnostics MATCHES "Startup failed; settings and parser configuration are preserved: No transport protocol enabled")
    message(FATAL_ERROR "Disabled transports did not report controlled startup failure: ${failed_result} ${failed_stdout}${failed_stderr}${failed_diagnostics}")
endif()
file(READ "${failed_settings}" preserved_settings)
file(READ "${failed_smi}" preserved_smi)
if(NOT preserved_settings STREQUAL settings_bytes OR NOT preserved_smi STREQUAL smi_bytes)
    message(FATAL_ERROR "Startup failure changed user settings/parser configuration")
endif()
message(STATUS "Disabled-transport startup fails safely and preserves settings/parser bytes")
