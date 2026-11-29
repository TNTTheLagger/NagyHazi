cmake_minimum_required(VERSION 3.5)
project(3dGame C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(3dGame
        src/main.c
        src/platform.c
        src/screen.c
        src/map.c
        src/player.c
        src/menu.c
        src/render.c
)

if(MSVC)
    target_compile_options(3dGame PRIVATE /W4 /WX)
else()
    target_compile_options(3dGame PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wformat=2
            -Wdouble-promotion
            -Wundef
            -Wnull-dereference
            -Werror
    )
endif()

target_link_libraries(3dGame PRIVATE ${CMAKE_THREAD_LIBS_INIT})

if(UNIX)
    target_compile_definitions(3dGame PRIVATE "_POSIX")
    target_link_libraries(3dGame PRIVATE m)
endif()