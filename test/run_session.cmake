# Feeds INPUT to ENGINE and checks its replies against those in EXPECTED
execute_process(
    COMMAND ${ENGINE} ${ARGUMENTS}
    INPUT_FILE ${INPUT}
    OUTPUT_VARIABLE output
    RESULT_VARIABLE result
)
message("${output}")

if(NOT result EQUAL 0)
    message(FATAL_ERROR "The engine exited with ${result}")
endif()

include(${EXPECTED})
foreach(pattern IN LISTS expected)
    string(REGEX MATCH "${pattern}" match "${output}")
    if(match STREQUAL "")
        message(FATAL_ERROR "Missing from the output, or out of order: ${pattern}")
    endif()
    string(FIND "${output}" "${match}" at)
    string(LENGTH "${match}" length)
    math(EXPR after "${at} + ${length}")
    string(SUBSTRING "${output}" ${after} -1 output)
endforeach()
