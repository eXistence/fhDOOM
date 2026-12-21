
MACRO(add_msvc_precompiled_header PrecompiledHeader SourcesVar)
  IF(MSVC)
    GET_FILENAME_COMPONENT(PrecompiledBasename ${PrecompiledHeader} NAME_WE)

    SET(PrecompiledSource ${CMAKE_CURRENT_BINARY_DIR}/precompiled.cpp)    
    # one pch per configuration, otherwise building Release breaks Debug and vice versa
    SET(PrecompiledBinary ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_CFG_INTDIR}/precompiled.pch)

    FILE(WRITE ${PrecompiledSource} "//generated cpp for precompiled header, DO NOT EDIT!\n#include \"${PrecompiledHeader}\"" )

    SET(Sources ${${SourcesVar}})

    set_property(
      SOURCE ${PrecompiledSource}
      APPEND_STRING 
      PROPERTY COMPILE_FLAGS " /Yc\"${PrecompiledHeader}\" /Fp\"${PrecompiledBinary}\" "
    )

    set_property(
      SOURCE ${Sources}
      APPEND_STRING 
      PROPERTY COMPILE_FLAGS " /Yu\"${PrecompiledHeader}\" /Fp\"${PrecompiledBinary}\" "
    )    

    # Add precompiled header to SourcesVar
    LIST(APPEND ${SourcesVar} ${PrecompiledSource})
  ENDIF(MSVC)
ENDMACRO()

MACRO(add_force_include Header SourcesVar)
  SET(Sources ${${SourcesVar}})
  IF(MSVC)
    set_property(
      SOURCE ${Sources}
      APPEND_STRING 
      PROPERTY COMPILE_FLAGS " /FI\"${Header}\" "
    )
  ELSE()
    set_property(
      SOURCE ${Sources}
      APPEND_STRING 
      PROPERTY COMPILE_FLAGS " -include \"${Header}\" "
    )    
  ENDIF()
ENDMACRO()

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# architecture the binaries are built for (must match CPUSTRING in sys_public.h).
# ID_ENFORCE32BIT only has an effect on linux, on windows the generator platform (-A) decides.
IF(CMAKE_SIZEOF_VOID_P EQUAL 8 AND NOT (UNIX AND ID_ENFORCE32BIT))
  SET(ID_ARCH "x64")
ELSE()
  SET(ID_ARCH "x86")
ENDIF()


if ("${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang")
  add_definitions(-DID_ENABLE_CURL=0)
  add_definitions(-DXTHREADS)
  SET(CMAKE_CXX_FLAGS "-std=c++11 -Wno-format-security -Wno-invalid-offsetof -fvisibility=hidden -fno-unsafe-math-optimizations -fno-strict-aliasing -fPIC")
  SET(CMAKE_CXX_FLAGS_DEBUG "-g -fno-omit-frame-pointer -O0")
  SET(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -msse2")
elseif ("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU")
  add_definitions(-DID_ENABLE_CURL=0)
  add_definitions(-DXTHREADS)
  SET(CMAKE_CXX_FLAGS "-std=c++11 -Wno-format-security -Wno-invalid-offsetof -fvisibility=hidden -fno-unsafe-math-optimizations -fno-strict-aliasing -fPIC")
  SET(CMAKE_CXX_FLAGS_DEBUG "-g -fno-omit-frame-pointer -O0")
  SET(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -msse2")
elseif ("${CMAKE_CXX_COMPILER_ID}" STREQUAL "MSVC")
  IF(ID_ALLOW_TOOLS)
    add_definitions(-DID_ALLOW_TOOLS)
  ENDIF()

  IF(ID_UNICODE)
    add_definitions(-D_UNICODE)
  ENDIF()

  SET(CMAKE_EXE_LINKER_FLAGS "/STACK:16777216,16777216")

  SET(CMAKE_CXX_FLAGS         "/DWIN32 /D_WIN32 /D_WINDOWS /EHsc /GR /fp:fast /GS- /MP /W3 /D_CRT_SECURE_NO_DEPRECATE /D_CRT_NONSTDC_NO_DEPRECATE /FC")
  IF(CMAKE_SIZEOF_VOID_P EQUAL 4)
    # 32bit time_t is only allowed on 32bit Windows (the CRT rejects it with _WIN64)
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /D_USE_32BIT_TIME_T")
  ENDIF()
  SET(CMAKE_CXX_FLAGS_DEBUG   "/D_DEBUG /MTd /Od /Zi")
  SET(CMAKE_CXX_FLAGS_RELEASE "/MT /O2 /GL")  
  SET(CMAKE_CXX_FLAGS_RELWITHDEBINFO "/MT /O2 /GL /Zi")

  SET(CMAKE_C_FLAGS         ${CMAKE_CXX_FLAGS})    
  SET(CMAKE_C_FLAGS_DEBUG   ${CMAKE_CXX_FLAGS_DEBUG})
  SET(CMAKE_C_FLAGS_RELEASE ${CMAKE_CXX_FLAGS_RELEASE})    
  SET(CMAKE_C_FLAGS_RELWITHDEBINFO ${CMAKE_CXX_FLAGS_RELWITHDEBINFO})        

  SET_PROPERTY(GLOBAL PROPERTY PREDEFINED_TARGETS_FOLDER  "")
  SET_PROPERTY(GLOBAL PROPERTY USE_FOLDERS ON)
endif()

IF(UNIX)
    SET(CMAKE_SHARED_LIBRARY_PREFIX "")
ENDIF()

MACRO(set_cpu_arch target)
  IF(UNIX)
    IF(CMAKE_SIZEOF_VOID_P EQUAL 8 AND ID_ENFORCE32BIT)
      set_target_properties(${target} PROPERTIES COMPILE_FLAGS "-m32" LINK_FLAGS "-m32")
    ENDIF()
  ENDIF()
ENDMACRO(set_cpu_arch)

# third-party code is compiled without warnings, we don't fix them there
MACRO(disable_warnings target)
  IF(MSVC)
    target_compile_options(${target} PRIVATE /W0)
  ELSE()
    target_compile_options(${target} PRIVATE -w)
  ENDIF()
ENDMACRO(disable_warnings)