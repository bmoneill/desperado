add_executable(desperado main.c position.c position.h)

# Set the version for the executables
target_compile_definitions(desperado PRIVATE VERSION="${GIT_COMMIT_HASH}")

# Include the source directory for the executables
include_directories(${PROJECT_SOURCE_DIR}/src)

install(TARGETS desperado RUNTIME DESTINATION bin)
