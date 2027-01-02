cmake_minimum_required(VERSION 3.16)

project(map_rendering LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL3 REQUIRED)

add_executable(${PROJECT_NAME}
    src/main.c
    src/display.c
    src/shapes.c
    src/render.c
)

target_link_libraries(map_rendering PRIVATE SDL3::SDL3)

target_include_directories(${PROJECT_NAME} PRIVATE
    include
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
endif()
