include_directories(${CMAKE_SOURCE_DIR}/src)

# Judges the games that match.rb plays
add_executable(referee referee.c)
target_link_libraries(referee PRIVATE desperado_static)
