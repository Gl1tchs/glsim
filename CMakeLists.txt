cmake_minimum_required(VERSION 3.15...4.0)

project(glsim VERSION 0.1.0)

# ------------------------------------------------------------------------------
# Options
# ------------------------------------------------------------------------------
option(GL_BUILD_TESTS "Build tests" ON)
option(GL_BUILD_SANDBOX "Build sandbox application" ON)

# ------------------------------------------------------------------------------
# Configuration
# ------------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Append into module path for our own configurations
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(GL_DEBUG_BUILD)
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_definitions(GL_RELEASE_BUILD)
elseif(CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
    add_compile_definitions(GL_DEBUG_BUILD)
    add_compile_definitions(GL_RELEASE_BUILD)
elseif(CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
    add_compile_definitions(GL_RELEASE_BUILD)
    add_compile_definitions(GL_DIST_BUILD)
endif()

# ------------------------------------------------------------------------------
# Dependencies
# ------------------------------------------------------------------------------
set(GPUKIT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GPUKIT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GPUKIT_BUILD_COMPUTE_MODULE OFF CACHE BOOL "" FORCE)
set(GPUKIT_ENABLE_POSITION_INDEPENDENT_CODE ON CACHE BOOL "" FORCE)
add_subdirectory(external/gpukit)

add_subdirectory(external/pybind11)

# Build shaders
add_subdirectory(shaders)

# ------------------------------------------------------------------------------
# glsim static library
# ------------------------------------------------------------------------------
file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS "src/*.cpp" "src/*.h" "src/*.inl")

add_library(glsim STATIC ${SOURCE_FILES})
add_dependencies(glsim glsim_shaders)

target_include_directories(glsim PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src/
    ${CMAKE_BINARY_DIR}/include
    ${CMAKE_CURRENT_LIST_DIR}/external/gpukit/misc
    ${CMAKE_CURRENT_LIST_DIR}/external/stb
)

target_link_libraries(glsim PUBLIC gpukit::gpukit)

target_precompile_headers(glsim PUBLIC src/pch.h)

# If not headless mode link into SDL2
if(NOT GL_HEADLESS)
    find_package(SDL2 REQUIRED)
    if(TARGET SDL2::SDL2)
        target_link_libraries(glsim PUBLIC SDL2::SDL2)
    else()
        target_include_directories(glsim PUBLIC ${SDL2_INCLUDE_DIRS})
        target_link_libraries(glsim PUBLIC ${SDL2_LIBRARIES})
    endif()
else()
    target_compile_definitions(glsim PUBLIC GL_HEADLESS)
endif()


# ------------------------------------------------------------------------------
# Tests / Sandbox
# ------------------------------------------------------------------------------
if(GL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if (GL_BUILD_SANDBOX)
    add_subdirectory(sandbox)
endif()

# ------------------------------------------------------------------------------
# glsim python bindings
# ------------------------------------------------------------------------------
python_add_library(_glsim
    MODULE
    ${CMAKE_CURRENT_LIST_DIR}/glsim/bindings.cpp
    ${CMAKE_CURRENT_LIST_DIR}/glsim/bindings/array_bridge.cpp
    ${CMAKE_CURRENT_LIST_DIR}/glsim/bindings/bind_math.cpp
    ${CMAKE_CURRENT_LIST_DIR}/glsim/bindings/bind_components.cpp
    ${CMAKE_CURRENT_LIST_DIR}/glsim/bindings/bind_ecs.cpp
    ${CMAKE_CURRENT_LIST_DIR}/glsim/bindings/bind_systems.cpp
    ${CMAKE_CURRENT_LIST_DIR}/glsim/bindings/bind_input.cpp
    WITH_SOABI
)

target_link_libraries(_glsim PRIVATE glsim pybind11::headers)

# We tell CMake to output the binaries directly into the Python package folder
set_target_properties(_glsim PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/glsim"
)

# The install directory is the output (wheel) directory
install(TARGETS _glsim DESTINATION "glsim")
