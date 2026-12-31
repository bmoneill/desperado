# Times move generation. Only the test build makes it by default, so that CI compiles it. Build it
# without the tests to measure speed, since they add coverage instrumentation.
add_executable(perft perft.c)
target_link_libraries(perft PRIVATE desperado_static)
if(NOT TEST)
  set_target_properties(perft PROPERTIES EXCLUDE_FROM_ALL TRUE)
endif()

# Judges the games that match.rb plays
if(TEST)
  add_executable(referee referee.c)
  target_link_libraries(referee PRIVATE desperado_static)
endif()
