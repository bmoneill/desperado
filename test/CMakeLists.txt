function(add_desperado_test name)
  set(test_src "${CMAKE_CURRENT_SOURCE_DIR}/test_${name}.c")
  set(runner_src "${CMAKE_CURRENT_BINARY_DIR}/test_${name}_runner.c")

  add_custom_command(
        OUTPUT ${runner_src}
        COMMAND ruby ${CMAKE_SOURCE_DIR}/external/Unity/auto/generate_test_runner.rb ${test_src} ${runner_src}
        DEPENDS ${test_src} ${CMAKE_SOURCE_DIR}/external/Unity/auto/generate_test_runner.rb
        COMMENT "Generating ${runner_src}"
    )

  # Define the test executable
  add_executable(${name}_tests ${test_src} ${runner_src})
  # Link statically: Windows has no rpath, so the tests would not find libdesperado.dll at runtime
  target_link_libraries(${name}_tests desperado_static Unity)

  # Register as a CTest test
  add_test(NAME ${name} COMMAND ${name}_tests)
  set_tests_properties(${name} PROPERTIES TIMEOUT 60)
endfunction()

add_desperado_test(pawn_movement)
add_desperado_test(knight_movement)
add_desperado_test(bishop_movement)
add_desperado_test(rook_movement)
add_desperado_test(queen_movement)
add_desperado_test(king_movement)
add_desperado_test(attack_detection)
add_desperado_test(position)
add_desperado_test(fen)
add_desperado_test(execute_move)
add_desperado_test(legal_moves)
add_desperado_test(perft)
add_desperado_test(evaluation)
add_desperado_test(search)
add_desperado_test(notation)
add_desperado_test(hash)
add_desperado_test(attacks)
add_desperado_test(transposition)
add_desperado_test(book)

# Runs the executable on the scripted session in ${name}_session.txt
function(add_session_test name)
  add_test(NAME ${name}
      COMMAND ${CMAKE_COMMAND}
          -DENGINE=$<TARGET_FILE:desperado_cli>
          -DARGUMENTS=${ARGN}
          -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/${name}_session.txt
          -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/${name}_expected.cmake
          -P ${CMAKE_CURRENT_SOURCE_DIR}/run_session.cmake)
  set_tests_properties(${name} PROPERTIES TIMEOUT 60)
endfunction()

if(TARGET desperado_cli)
  add_session_test(xboard)
  add_session_test(xboard_draws)
  add_session_test(xboard_rejected)
  add_session_test(uci)
  add_session_test(terminal play)

  # Sends commands one at a time, to check that each is answered, and soon enough
  add_test(NAME replies
      COMMAND ruby ${CMAKE_CURRENT_SOURCE_DIR}/test_replies.rb $<TARGET_FILE:desperado_cli>)
  set_tests_properties(replies PROPERTIES TIMEOUT 120)

  # Plays full games against itself, checking for illegal moves, crashes and losses on time. The
  # margin is generous since CI machines may be busy.
  add_test(NAME full_game
      COMMAND ruby ${CMAKE_SOURCE_DIR}/tools/match.rb --referee $<TARGET_FILE:referee>
          --games 4 --concurrency 2 --time 1+0.01 --margin 1000 --verbose $<TARGET_FILE:desperado_cli>)
  set_tests_properties(full_game PROPERTIES TIMEOUT 300)
endif()
