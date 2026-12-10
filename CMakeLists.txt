cmake_minimum_required(VERSION 3.16)
project(calculatrice_maths LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Module opérations algébriques de base
add_library(eval_base STATIC
    maths/base/eval_base.cc
)
target_include_directories(eval_base PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/maths
    ${CMAKE_CURRENT_SOURCE_DIR}/maths/base
)

# 2. Module étude sur R
add_library(etude_r STATIC
    maths/r/etude_r.cc
)
target_include_directories(etude_r PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/maths/r)
target_link_libraries(etude_r PUBLIC eval_base m)

# 3. Module étude sur R^2
add_library(etude_r2 STATIC
    maths/r2/etude_r2.cc
)
target_include_directories(etude_r2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/maths/r2)
target_link_libraries(etude_r2 PUBLIC eval_base m)

# 4. Module étude sur C
add_library(etude_c STATIC
    maths/c/etude_c.cc
)
target_include_directories(etude_c PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/maths/c)
target_link_libraries(etude_c PUBLIC eval_base m)

# 5. Exécutable hôte (SDK du prof + ton interface)
find_package(SDL2 QUIET)
if(NOT SDL2_FOUND)
    find_package(SDL QUIET)
endif()

add_executable(host_app
    main.cpp
    k_csdk.c
    k_hw.c
)

target_compile_definitions(host_app PRIVATE SDL _GNU_SOURCE=1 _REENTRANT)
target_compile_options(host_app PRIVATE -Wall -Wextra -g)
target_include_directories(host_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(host_app PRIVATE
    etude_r
    etude_r2
    etude_c
    eval_base
    m
)

if(SDL2_FOUND)
    target_compile_definitions(host_app PRIVATE SDL2)
    target_include_directories(host_app PRIVATE ${SDL2_INCLUDE_DIRS} /usr/include/SDL2)
    target_link_libraries(host_app PRIVATE ${SDL2_LIBRARIES})
elseif(SDL_FOUND)
    target_include_directories(host_app PRIVATE ${SDL_INCLUDE_DIRS})
    target_link_libraries(host_app PRIVATE ${SDL_LIBRARIES})
else()
    target_include_directories(host_app PRIVATE /usr/include/SDL)
    target_link_libraries(host_app PRIVATE SDL)
endif()