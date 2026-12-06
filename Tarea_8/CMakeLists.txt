cmake_minimum_required(VERSION 3.20)

project(SistemaBiblioteca
    VERSION 1.0.0
    DESCRIPTION "Sistema de Gestion de Biblioteca en C"
    LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Tipo de compilacion" FORCE)
endif()

option(BIBLIOTECA_BUILD_TESTS "Compilar la suite de pruebas del nucleo" ON)

set(BIBLIOTECA_FUENTES_NUCLEO
    src/app.c
    src/dominio/devolucion.c
    src/dominio/empleado.c
    src/dominio/estudiante.c
    src/dominio/historial.c
    src/dominio/libro.c
    src/dominio/prestamo.c
    src/persistencia/almacen.c
    src/persistencia/archivo.c
    src/persistencia/configuracion.c
    src/persistencia/journal.c
    src/persistencia/json.c
    src/util/error.c
    src/util/fechas.c
    src/util/memoria.c
    src/util/texto.c
    src/util/validacion.c)

set(BIBLIOTECA_FUENTES_UI
    src/ui/comun.c
    src/ui/consola.c
    src/ui/pantallas.c
    src/ui/tui.c)

add_library(cjson STATIC third_party/cJSON/cJSON.c)
target_include_directories(cjson PUBLIC third_party/cJSON)

add_library(biblioteca_core STATIC ${BIBLIOTECA_FUENTES_NUCLEO})
target_include_directories(biblioteca_core PUBLIC src)
target_link_libraries(biblioteca_core PUBLIC cjson)

if(MSVC)
    target_compile_options(biblioteca_core PRIVATE /W4)
else()
    target_compile_options(biblioteca_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(sistema_biblioteca src/main.c ${BIBLIOTECA_FUENTES_UI})
target_link_libraries(sistema_biblioteca PRIVATE biblioteca_core)

if(MSVC)
    target_compile_options(sistema_biblioteca PRIVATE /W4)
else()
    target_compile_options(sistema_biblioteca PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_link_libraries(sistema_biblioteca PRIVATE user32)
endif()

if(BIBLIOTECA_BUILD_TESTS)
    enable_testing()
    add_executable(test_core tests/test_core.c)
    target_link_libraries(test_core PRIVATE biblioteca_core)
    if(MSVC)
        target_compile_options(test_core PRIVATE /W4)
    else()
        target_compile_options(test_core PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    if(WIN32)
        target_link_libraries(test_core PRIVATE user32)
    endif()
    add_test(NAME nucleo COMMAND test_core)
endif()
