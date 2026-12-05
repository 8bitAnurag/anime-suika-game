cmake_minimum_required(VERSION 3.20)
project(anime_suika LANGUAGES C CXX)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 6.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

FetchContent_Declare(
    raygui
    GIT_REPOSITORY https://github.com/raysan5/raygui.git
    GIT_TAG 5.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raygui)

add_executable(anime_suika
    src/main.cpp
)

target_link_libraries(anime_suika PRIVATE raylib)
target_include_directories(anime_suika SYSTEM PRIVATE ${raygui_SOURCE_DIR}/src)
target_compile_options(anime_suika PRIVATE -Wall -Wextra -Wpedantic)

if(EMSCRIPTEN)
    set_target_properties(anime_suika PROPERTIES
        OUTPUT_NAME "index"
        SUFFIX ".html"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/public"
    )
    target_link_options(anime_suika PRIVATE
        "-sUSE_GLFW=3"
        "-sALLOW_MEMORY_GROWTH=1"
        "--preload-file" "${CMAKE_SOURCE_DIR}/assets@/assets"
        "--shell-file" "${CMAKE_SOURCE_DIR}/web/shell.html"
    )
elseif(MINGW)
    target_link_options(anime_suika PRIVATE -static-libgcc -static-libstdc++)
endif()

target_compile_features(anime_suika PRIVATE cxx_std_20)
set_target_properties(anime_suika PROPERTIES CXX_EXTENSIONS OFF)