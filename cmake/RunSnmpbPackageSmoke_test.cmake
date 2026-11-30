cmake_minimum_required(VERSION 3.22)
if(NOT DEFINED SNMPB_FIXTURE_DIR)
    message(FATAL_ERROR "An isolated fixture directory is required")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/ReleaseLabel.cmake")
file(REMOVE_RECURSE "${SNMPB_FIXTURE_DIR}")
set(package "${SNMPB_FIXTURE_DIR}/extracted/MIB-Navigator-${SNMPB_RELEASE_LABEL}-fixture")
set(source "${SNMPB_FIXTURE_DIR}/source")
file(MAKE_DIRECTORY "${package}" "${source}")
file(WRITE "${package}/preserve.txt" "package sentinel")
file(WRITE "${source}/preserve.txt" "source sentinel")
set(unsafe_states "${package}" "${package}/nested" "${SNMPB_FIXTURE_DIR}/extracted"
                  "${source}" "${SNMPB_FIXTURE_DIR}")
set(alias "${SNMPB_FIXTURE_DIR}/package-alias")
file(CREATE_LINK "${package}" "${alias}" SYMBOLIC RESULT link_result)
if(link_result STREQUAL "0")
    list(APPEND unsafe_states "${alias}" "${alias}/not-created/nested")
else()
    message(STATUS "Symbolic-link case unavailable on this host: ${link_result}")
endif()
foreach(state IN LISTS unsafe_states)
    execute_process(COMMAND "${CMAKE_COMMAND}"
        "-DSNMPB_EXTRACT_DIR=${SNMPB_FIXTURE_DIR}/extracted"
        "-DSNMPB_SOURCE_DIR=${source}" "-DSNMPB_SMOKE_DIR=${state}"
        -P "${CMAKE_CURRENT_LIST_DIR}/RunSnmpbPackageSmoke.cmake"
        RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(result EQUAL 0 OR NOT "${err}" MATCHES "must not overlap")
        message(FATAL_ERROR "An unsafe state reset path was not rejected: ${state}\n${out}${err}")
    endif()
    if(NOT EXISTS "${package}/preserve.txt" OR NOT EXISTS "${source}/preserve.txt")
        message(FATAL_ERROR "The rejected configuration altered package/source data")
    endif()
endforeach()
execute_process(COMMAND "${CMAKE_COMMAND}"
    "-DSNMPB_EXTRACT_DIR=${SNMPB_FIXTURE_DIR}/extracted"
    "-DSNMPB_SOURCE_DIR=${source}" -DSNMPB_SMOKE_DIR=
    -P "${CMAKE_CURRENT_LIST_DIR}/RunSnmpbPackageSmoke.cmake"
    RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(result EQUAL 0 OR NOT "${err}" MATCHES "requires nonempty")
    message(FATAL_ERROR "Empty isolated state was not rejected: ${out}${err}")
endif()
message(STATUS "Unsafe/empty package smoke state paths are rejected without touching data")
