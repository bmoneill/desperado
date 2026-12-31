include(GNUInstallDirs)

set(LIBRARY_NAME "desperado")
set(LIBRARY_BASE_PATH ".")

set(DEFINITIONS _DEFAULT_SOURCE _BSD_SOURCE _XOPEN_SOURCE=700 _FILE_OFFSET_BITS=64)

# Warnings
set(WARNINGS -pedantic -Wall -Wextra -Wno-unused-parameter -Wno-unused-function
    -Wno-unused-variable -Wno-missing-field-initializers)
if(WERROR)
    list(APPEND WARNINGS -Werror)
endif()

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

# clock.h is left out, since only the library and the executable use it
set(LIBRARY_PUBLIC_HEADERS
 "${LIBRARY_BASE_PATH}/attacks.h"
 "${LIBRARY_BASE_PATH}/book.h"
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

set_target_properties(${LIBRARY_NAME} PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)

# The executable, tools and tests link the static library, so they use its PUBLIC settings too
target_include_directories(${LIBRARY_NAME}_static PUBLIC ${LIBRARY_BASE_PATH})
target_compile_definitions(${LIBRARY_NAME} PRIVATE ${DEFINITIONS})
target_compile_definitions(${LIBRARY_NAME}_static PUBLIC ${DEFINITIONS})
target_compile_options(${LIBRARY_NAME} PRIVATE ${WARNINGS} -Wmissing-prototypes -Wshadow)
target_compile_options(${LIBRARY_NAME}_static
    PUBLIC ${WARNINGS}
    PRIVATE -Wmissing-prototypes -Wshadow
)

# Search runs on several threads
find_package(Threads REQUIRED)
target_link_libraries(${LIBRARY_NAME} PUBLIC Threads::Threads)
target_link_libraries(${LIBRARY_NAME}_static PUBLIC Threads::Threads)

# Coverage
if(TEST)
    # The tests link the static library, so its coverage link flags must reach them (PUBLIC)
    # Search runs on several threads, which corrupt the counts unless they are updated atomically
    target_compile_options(${LIBRARY_NAME}_static
        PRIVATE "-fprofile-arcs" "-ftest-coverage" "-fprofile-update=atomic")
    target_link_options(${LIBRARY_NAME}_static PUBLIC "-fprofile-arcs" "-ftest-coverage")
endif()

# The engine that chess GUIs run. The target name differs because the library has taken
# "desperado". It links statically, so that it runs without the shared library being installed.
if(NOT LIBONLY)
    add_executable(desperado_cli main.c input.c protocol.c terminal.c uci.c xboard.c)
    set_target_properties(desperado_cli PROPERTIES OUTPUT_NAME desperado)
    target_compile_definitions(desperado_cli PRIVATE DESPERADO_VERSION="${DESPERADO_VERSION}")
    target_compile_options(desperado_cli PRIVATE -Wmissing-prototypes -Wshadow)
    target_link_libraries(desperado_cli PRIVATE desperado_static)
    install(TARGETS desperado_cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

# Library installation directives
INSTALL (
 TARGETS ${LIBRARY_NAME}
 LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

INSTALL (
 FILES ${LIBRARY_PUBLIC_HEADERS}
 DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/desperado
)
