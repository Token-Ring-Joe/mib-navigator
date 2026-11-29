cmake_minimum_required(VERSION 3.22)
if(NOT DEFINED SNMPB_STARTUP_DIR OR SNMPB_STARTUP_DIR STREQUAL "")
    message(FATAL_ERROR "SNMPB_STARTUP_DIR is required")
endif()
# Reset only the task-owned fixture, and explicitly select its collection so
# startup never discovers or seeds the user's default Documents/MIB folder.
file(REMOVE_RECURSE "${SNMPB_STARTUP_DIR}")
file(MAKE_DIRECTORY "${SNMPB_STARTUP_DIR}/snmpb.sourceforge.net"
                    "${SNMPB_STARTUP_DIR}/MIB-Library/Standards")
file(WRITE "${SNMPB_STARTUP_DIR}/snmpb.sourceforge.net/SnmpB.ini"
    "[mib-library]\nroot=${SNMPB_STARTUP_DIR}/MIB-Library\ncurrent-profile=builtin.standards-mib2\n")
