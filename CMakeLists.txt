cmake_minimum_required(VERSION 3.25)
project(farming_cards C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(EMSCRIPTEN)
  set(PLATFORM Web CACHE STRING "raylib platform" FORCE)
endif()

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 6.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

add_executable(farming_cards src/main.c)
target_link_libraries(farming_cards PRIVATE raylib)

if(MSVC)
  target_compile_options(farming_cards PRIVATE /W4)
else()
  target_compile_options(farming_cards PRIVATE -Wall -Wextra)
endif()

if(EMSCRIPTEN)
  # Produces index.html, index.js and index.wasm.
  set(SHELL_FILE ${CMAKE_SOURCE_DIR}/web/shell.html)
  set_target_properties(farming_cards PROPERTIES
    OUTPUT_NAME index
    SUFFIX .html
    LINK_DEPENDS ${SHELL_FILE}
  )
  target_link_options(farming_cards PRIVATE
    -sUSE_GLFW=3
    -sALLOW_MEMORY_GROWTH=1
    --shell-file ${SHELL_FILE}
  )
endif()
