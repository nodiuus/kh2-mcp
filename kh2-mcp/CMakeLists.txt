# CMakeList.txt : CMake project for kh2-mcp, include source and define
# project specific logic here.
#

# Add source to this project's executable.
add_executable (kh2-mcp "kh2-mcp.cpp" "kh2-mcp.h" "tools.cpp")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET kh2-mcp PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(kh2-mcp PRIVATE
    mcp-server
)

# TODO: Add tests and install targets if needed.
