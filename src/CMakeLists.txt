# Gather all .cpp files recursively in src/
file(GLOB_RECURSE SRC_FILES ${SRC_DIR}/DTL/main.cpp
                            ${SRC_DIR}/http/*.cpp
                            ${SRC_DIR}/socket/*.cpp
                            ${SRC_DIR}/utils/*.cpp
                            ${SRC_DIR}/common/*.cpp)

include_directories(${SRC_DIR}/http)
include_directories(${SRC_DIR}/socket)
include_directories(${SRC_DIR}/utils)
include_directories(${SRC_DIR}/common)

add_executable(DTL ${SRC_FILES})

# Set output directory for the binary
set_target_properties(DTL PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${BIN_DIR})

target_link_libraries(DTL pthread)

# Installation (optional)
install(TARGETS DTL DESTINATION bin)

# Usage instructions
message(STATUS "Build complete. Run with: ./bin/DTL [port] [www-root]")