cmake_minimum_required (VERSION 3.5.0)
project (fhDOOM)

OPTION(ID_ALLOW_TOOLS "Compile Tools" ON)
OPTION(ID_ALLOW_MAYA "Compile Maya Tools" ON)
OPTION(ID_UNICODE "Use unicode version of WIN32 API" OFF)

include(setup.cmake)

include_directories(neo/renderer)
include_directories(neo/glew)

# GLFW 3.5.1 without docs, examples, tests, deps and the update_mappings target (updates the list of gamepads)
SET(GLFW_BUILD_DOCS OFF)
SET(GLFW_INSTALL OFF)
# needs additional build tools and a GLEW with EGL support
SET(GLFW_BUILD_WAYLAND OFF)
# same static runtime as everything else, see setup.cmake
SET(USE_MSVC_RUNTIME_LIBRARY_DLL OFF)
add_subdirectory (neo/glfw)
set_target_properties(glfw PROPERTIES FOLDER 3rdParty)
disable_warnings(glfw)

add_subdirectory (neo/idlib)
IF("${CMAKE_CXX_COMPILER_ID}" STREQUAL "MSVC")
  add_subdirectory (neo/curl)
  add_subdirectory (neo/TypeInfo)
  if(ID_ALLOW_MAYA)
    add_subdirectory (neo/maya2md5)
  endif()
ENDIF()  
add_subdirectory (neo/MapBench)
add_subdirectory (neo/game)
add_subdirectory (neo/d3xp)
add_subdirectory (neo)


