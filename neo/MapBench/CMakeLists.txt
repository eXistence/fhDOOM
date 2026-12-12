SET(SOURCES
  ../framework/CVarSystem.cpp
  ../framework/CVarSystem.h
  ../framework/CmdSystem.cpp
  ../framework/CmdSystem.h
  ../framework/File.cpp
  ../framework/File.h
  ../framework/FileSystem.cpp
  ../framework/FileSystem.h
  ../framework/Unzip.cpp
  ../framework/Unzip.h
  main.cpp
)

add_executable(MapBench ${SOURCES})
# ID_TYPEINFO keeps CVarSystem.cpp from referencing the network code
target_compile_definitions(MapBench PRIVATE ID_TYPEINFO ID_ENABLE_CURL=0)
target_link_libraries(MapBench idlib)
SET_PROPERTY(TARGET MapBench PROPERTY FOLDER exes)
set_cpu_arch(MapBench)
