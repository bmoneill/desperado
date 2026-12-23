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
 "${LIBRARY_BASE_PATH}/evaluation.c"
 "${LIBRARY_BASE_PATH}/fen.c"
 "${LIBRARY_BASE_PATH}/movement.c"
 "${LIBRARY_BASE_PATH}/search.c"
)

set(LIBRARY_PUBLIC_HEADERS
 "${LIBRARY_BASE_PATH}/evaluation.h"
 "${LIBRARY_BASE_PATH}/fen.h"
 "${LIBRARY_BASE_PATH}/movement.h"
 "${LIBRARY_BASE_PATH}/position.h"
 "${LIBRARY_BASE_PATH}/search.h"
)

add_library (
 ${LIBRARY_NAME} SHARED ${LIBRARY_PUBLIC_SRC}
)

add_library (
 ${LIBRARY_NAME}_static STATIC ${LIBRARY_PUBLIC_SRC}
)

# Compiler definitions
if(TEST)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DTEST")
    # The tests link the static library, so its coverage link flags must reach them (PUBLIC)
    target_compile_options(${LIBRARY_NAME}_static PRIVATE "-fprofile-arcs" "-ftest-coverage")
    target_link_options(${LIBRARY_NAME}_static PUBLIC "-fprofile-arcs" "-ftest-coverage")
else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -ffast-math")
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
