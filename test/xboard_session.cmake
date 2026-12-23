# Feeds INPUT to ENGINE and checks its replies
execute_process(
    COMMAND ${ENGINE}
    INPUT_FILE ${INPUT}
    OUTPUT_VARIABLE output
    RESULT_VARIABLE result
)
message("${output}")

if(NOT result EQUAL 0)
    message(FATAL_ERROR "The engine exited with ${result}")
endif()

# Each must appear, in this order
set(expected
    "feature [^\n]*done=1"
    "Illegal move: e2e5"
    "\nmove [a-h][1-8][a-h][1-8]"
    "pong 1"
    "\n[0-9]+ 100001 [0-9]+ [0-9]+ a1a8"
    "move a1a8"
    "1-0 {White mates}"
    "pong 2"
)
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
