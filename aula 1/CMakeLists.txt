cmake_minimum_required(VERSION 3.16)
project(aula1_medicao LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Sem build type definido, usa Release (a flag -O de cada alvo é definida abaixo).
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de build" FORCE)
endif()

# No MSVC, o Debug adiciona /RTC1, que é incompatível com /O2.
if(MSVC)
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
endif()

# Mesmo código, dois executáveis: um sem otimização e um com -O3.
# Assim dá para comparar os dois lado a lado sem reconfigurar o projeto.
#   ./mandelbrot_O0
#   ./mandelbrot_O3
set(SOURCES mandelbrot.cpp)

function(add_bench_target name opt_gcc opt_msvc)
    add_executable(${name} ${SOURCES})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    if(MSVC)
        target_compile_options(${name} PRIVATE /W4 ${opt_msvc})
    else()
        # A última flag -O da linha de comando vence, e as opções do alvo
        # vêm depois das do build type.
        target_compile_options(${name} PRIVATE -Wall -Wextra ${opt_gcc})
    endif()
endfunction()

add_bench_target(mandelbrot_O0 -O0 /Od)
add_bench_target(mandelbrot_O3 -O3 /O2)
