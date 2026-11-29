cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/SnmpbTestTimeout.cmake")
foreach(required SNMPB_EXECUTABLE SNMPB_SHUTDOWN_DIR SNMPB_QT_BIN_DIR)
    if(NOT DEFINED ${required})
        message(FATAL_ERROR "Bounded shutdown: ${required} is not set")
    endif()
endforeach()

set(SNMPB_STARTUP_DIR "${SNMPB_SHUTDOWN_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/PrepareSnmpbStartupState.cmake")
snmpb_test_timeout(shutdown_timeout 30)
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=SMIPATH
    "QT_QPA_PLATFORM=offscreen" "PATH=${SNMPB_QT_BIN_DIR};$ENV{PATH}"
    "${SNMPB_EXECUTABLE}" --launch-smoke-test "${SNMPB_SHUTDOWN_DIR}"
    --startup-close-state ParserBlocked
    RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE err
    TIMEOUT ${shutdown_timeout})
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "Blocked parser did not exit normally within the bound: ${result}\n${out}${err}")
endif()
file(GLOB logs "${SNMPB_SHUTDOWN_DIR}/state/logs/MIB-Navigator-*.log")
set(diagnostics "")
foreach(path IN LISTS logs)
    file(READ "${path}" contents)
    string(APPEND diagnostics "${contents}")
endforeach()
foreach(expected "test parser worker is blocked" "a MIB parse was still running after 5000 ms"
                 "late quit save completed" "event loop returned code=0" "process normal exit")
    string(FIND "${diagnostics}" "${expected}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Shutdown evidence missing: ${expected}\n${diagnostics}")
    endif()
endforeach()
string(FIND "${diagnostics}" "still running after 5000 ms" deadline_position)
string(FIND "${diagnostics}" "late quit save completed" save_position)
if(NOT save_position GREATER deadline_position)
    message(FATAL_ERROR "Late save ran before the parser deadline was observed")
endif()
file(READ "${SNMPB_SHUTDOWN_DIR}/snmpb.sourceforge.net/SnmpB.ini" settings)
if(NOT settings MATCHES "late-quit-save=true" OR NOT settings MATCHES "\nstate=" OR
   NOT settings MATCHES "\nsize=")
    message(FATAL_ERROR "Forced shutdown did not flush late settings/window state: ${settings}")
endif()
message(STATUS "Blocked-parser application exit, late saves and log flush passed")
