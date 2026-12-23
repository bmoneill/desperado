project("desperado" C)

# Global Parameters
set(PROJECT_NAME "desperado")
set(LIBRARY_NAME "desperado")
#set(LIBRARY_VERSION_MAJOR dev)

include(GNUInstallDirs)

set(LIBRARY_BASE_PATH ".")

# Warnings
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Werror -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-missing-field-initializers -Wmissing-prototypes -Wshadow")

# Optimization
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -ffast-math")

# Debugging and Profiling
#set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g -pg -fsanitize=address,undefined -fno-omit-frame-pointer")

INCLUDE_DIRECTORIES (
 "${LIBRARY_BASE_PATH}"
)

set(LIBRARY_PUBLIC_SRC
 "${LIBRARY_BASE_PATH}/attacks.c"
 "${LIBRARY_BASE_PATH}/book.c"
 "${LIBRARY_BASE_PATH}/clock.c"
 "${LIBRARY_BASE_PATH}/evaluation.c"
 "${LIBRARY_BASE_PATH}/fen.c"
 "${LIBRARY_BASE_PATH}/hash.c"
 "${LIBRARY_BASE_PATH}/movement.c"
 "${LIBRARY_BASE_PATH}/notation.c"
 "${LIBRARY_BASE_PATH}/search.c"
 "${LIBRARY_BASE_PATH}/transposition.c"
)

set(LIBRARY_PUBLIC_HEADERS
 "${LIBRARY_BASE_PATH}/attacks.h"
 "${LIBRARY_BASE_PATH}/book.h"
 "${LIBRARY_BASE_PATH}/clock.h"
 "${LIBRARY_BASE_PATH}/evaluation.h"
 "${LIBRARY_BASE_PATH}/fen.h"
 "${LIBRARY_BASE_PATH}/hash.h"
 "${LIBRARY_BASE_PATH}/movement.h"
 "${LIBRARY_BASE_PATH}/notation.h"
 "${LIBRARY_BASE_PATH}/position.h"
 "${LIBRARY_BASE_PATH}/search.h"
 "${LIBRARY_BASE_PATH}/transposition.h"
)

add_library (
 ${LIBRARY_NAME} SHARED ${LIBRARY_PUBLIC_SRC}
)

add_library (
 ${LIBRARY_NAME}_static STATIC ${LIBRARY_PUBLIC_SRC}
)

# Search runs on several threads
find_package(Threads REQUIRED)
target_link_libraries(${LIBRARY_NAME} PUBLIC Threads::Threads)
target_link_libraries(${LIBRARY_NAME}_static PUBLIC Threads::Threads)

# Compiler definitions
if(TEST)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DTEST")
    # The tests link the static library, so its coverage link flags must reach them (PUBLIC)
    target_compile_options(${LIBRARY_NAME}_static PRIVATE "-fprofile-arcs" "-ftest-coverage")
    target_link_options(${LIBRARY_NAME}_static PUBLIC "-fprofile-arcs" "-ftest-coverage")
else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -ffast-math")
endif()

# The engine that chess GUIs run. The target name differs because the library has taken
# "desperado". It links statically, so that it runs without the shared library being installed.
if(NOT LIBONLY)
    add_executable(desperado_cli main.c input.c protocol.c terminal.c uci.c xboard.c)
    set_target_properties(desperado_cli PROPERTIES OUTPUT_NAME desperado)
    target_link_libraries(desperado_cli PRIVATE desperado_static)
    install(TARGETS desperado_cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

# Library installation directives
INSTALL (
 TARGETS ${LIBRARY_NAME}
 LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

foreach(header IN LISTS LIBRARY_PUBLIC_HEADERS)
    get_filename_component(header_name ${header} NAME)
    install(FILES ${header} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/enigma RENAME ${header_name})
endforeach()
