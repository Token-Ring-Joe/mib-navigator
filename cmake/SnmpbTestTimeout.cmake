# Keep normal CI deadlines unchanged while allowing slower sanitizer workflows.
if(NOT DEFINED SNMPB_TEST_TIMEOUT_SCALE)
    set(SNMPB_TEST_TIMEOUT_SCALE 1)
endif()
if(NOT SNMPB_TEST_TIMEOUT_SCALE MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "SNMPB_TEST_TIMEOUT_SCALE must be a positive integer")
endif()

function(snmpb_test_timeout output seconds)
    math(EXPR scaled "${seconds} * ${SNMPB_TEST_TIMEOUT_SCALE}")
    set(${output} "${scaled}" PARENT_SCOPE)
endfunction()
