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

add_executable(farming_cards src/main.c src/farm.c src/history.c src/settings.c src/sprites.c)
target_link_libraries(farming_cards PRIVATE raylib)

# The graphics: "sprites-outlined", or "sprites" for the first set.
set(SPRITE_SET sprites-outlined)
set(SPRITE_FOLDER ${CMAKE_SOURCE_DIR}/assets/${SPRITE_SET})
if(EMSCRIPTEN)
  target_compile_definitions(farming_cards PRIVATE SPRITE_FOLDER="/sprites")
else()
  target_compile_definitions(farming_cards PRIVATE SPRITE_FOLDER="${SPRITE_FOLDER}")
endif()

if(MSVC)
  target_compile_options(farming_cards PRIVATE /W4)
else()
  target_compile_options(farming_cards PRIVATE -Wall -Wextra)
endif()

if(NOT EMSCRIPTEN)
  enable_testing()
  add_executable(test_farm tests/test_farm.c src/farm.c src/history.c src/settings.c)
  target_include_directories(test_farm PRIVATE src)
  if(UNIX)
    target_link_libraries(test_farm PRIVATE m)
  endif()
  add_test(NAME farm COMMAND test_farm)
endif()

if(EMSCRIPTEN)
  # Produces index.html, index.js and index.wasm.
  set(SHELL_FILE ${CMAKE_SOURCE_DIR}/web/shell.html)
  # The sprites go into index.wasm, so changing one builds it again.
  file(GLOB_RECURSE SPRITES CONFIGURE_DEPENDS ${SPRITE_FOLDER}/*.png)
  set_target_properties(farming_cards PROPERTIES
    OUTPUT_NAME index
    SUFFIX .html
    LINK_DEPENDS "${SHELL_FILE};${SPRITES}"
  )
  target_link_options(farming_cards PRIVATE
    -sUSE_GLFW=3
    -sALLOW_MEMORY_GROWTH=1
    -sEXPORTED_RUNTIME_METHODS=ccall
    --shell-file ${SHELL_FILE}
    "SHELL:--embed-file \"${SPRITE_FOLDER}@/sprites\""
  )
endif()
