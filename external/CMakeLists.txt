set(EXT ${CMAKE_CURRENT_SOURCE_DIR})

# ---- GLFW 3.1.2 (CMake 4+ rejects its old minimum-version line without this)
if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
  set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
endif()
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
add_subdirectory(${EXT}/glfw-3.1.2 glfw EXCLUDE_FROM_ALL)

add_library(dao_glfw INTERFACE)
target_link_libraries(dao_glfw INTERFACE glfw)
target_include_directories(dao_glfw SYSTEM INTERFACE ${EXT}/glfw-3.1.2/include)
# target_compile_definitions(dao_glm INTERFACE GLM_ENABLE_EXPERIMENTAL GLM_FORCE_RADIANS)

# GLFW 3.1.2 builds as a static library, so its platform dependencies must be linked by us.
if(APPLE)
  target_link_libraries(dao_glfw INTERFACE
    "-framework Cocoa"
    "-framework IOKit"
    "-framework CoreFoundation"
    "-framework CoreVideo"
    "-framework OpenGL")
elseif(WIN32)
  target_link_libraries(dao_glfw INTERFACE opengl32 gdi32 winmm)
elseif(UNIX)
  find_package(OpenGL REQUIRED)
  find_package(X11 REQUIRED)
  find_package(Threads REQUIRED)
  target_link_libraries(dao_glfw INTERFACE
    ${X11_LIBRARIES} ${X11_Xrandr_LIB} ${X11_Xinerama_LIB}
    ${X11_Xcursor_LIB} ${X11_Xi_LIB} ${X11_Xxf86vm_LIB}
    ${OPENGL_gl_LIBRARY} Threads::Threads ${CMAKE_DL_LIBS} m)
endif()



# ---- glad (OpenGL 3.3 core)
add_library(dao_glad STATIC ${EXT}/glad-3.3/src/gl.c)
target_include_directories(dao_glad PUBLIC ${EXT}/glad-3.3/include)
target_link_libraries(dao_glad PUBLIC ${CMAKE_DL_LIBS})

# ---- GLM 0.9.7.1 (header only)
add_library(dao_glm INTERFACE)
target_include_directories(dao_glm SYSTEM INTERFACE ${EXT}/glm-0.9.7.1)
target_compile_definitions(dao_glm INTERFACE GLM_ENABLE_EXPERIMENTAL)

# ---- stb: <stb/stb_image.h> and plain "stb_image.h" both resolve
add_library(dao_stb INTERFACE)
target_include_directories(dao_stb SYSTEM INTERFACE ${EXT} ${EXT}/stb)

# ---- tinygltf (header only). Code includes <tinygltf.h>.
add_library(dao_tinygltf INTERFACE)
set(DAO_SHIM_DIR ${CMAKE_BINARY_DIR}/generated)
if(EXISTS ${EXT}/tinygltf/tinygltf.h)
  target_include_directories(dao_tinygltf SYSTEM INTERFACE ${EXT}/tinygltf)
else()
  if(EXISTS ${EXT}/tinygltf/tiny_gltf.h)
    set(TG_DIR ${EXT}/tinygltf)
  else()
    message(STATUS "external/tinygltf not found: fetching tinygltf with FetchContent")
    include(FetchContent)
    set(TINYGLTF_HEADER_ONLY ON CACHE BOOL "" FORCE)
    set(TINYGLTF_INSTALL OFF CACHE BOOL "" FORCE)
    set(TINYGLTF_BUILD_LOADER_EXAMPLE OFF CACHE BOOL "" FORCE)
    set(TINYGLTF_BUILD_GL_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(TINYGLTF_BUILD_VALIDATOR_EXAMPLE OFF CACHE BOOL "" FORCE)
    set(TINYGLTF_BUILD_BUILDER_EXAMPLE OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(tinygltf GIT_REPOSITORY https://github.com/syoyo/tinygltf.git GIT_TAG v2.9.3)
    FetchContent_MakeAvailable(tinygltf)
    set(TG_DIR ${tinygltf_SOURCE_DIR})
  endif()
  file(WRITE ${DAO_SHIM_DIR}/tinygltf.h "#pragma once\n#include <tiny_gltf.h>\n")
  target_include_directories(dao_tinygltf SYSTEM INTERFACE ${TG_DIR} ${DAO_SHIM_DIR})
endif()
