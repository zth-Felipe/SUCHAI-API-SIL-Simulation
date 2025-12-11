# Versión mínima de CMake
cmake_minimum_required(VERSION 3.10)

# Nombre del proyecto
project(InterfaceSuchaiSIL C)

# Establecer el estándar de C
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED True)

# --- Encontrar la biblioteca ZeroMQ ---

# 1. Encontrar la herramienta PkgConfig, que sabe dónde están las bibliotecas
find_package(PkgConfig REQUIRED)

# 2. Usar PkgConfig para encontrar 'libzmq'
#    Esto crea las variables ZMQ_INCLUDE_DIRS y ZMQ_LIBRARIES
pkg_check_modules(ZMQ REQUIRED libzmq)

# --- Compilar el ejecutable ---

# 1. Añadir el ejecutable (se llamará 'fs_wrapper')
add_executable(fs_wrapper src/fs_wrapper.c)

# 2. Decirle a CMake que incluya los directorios de cabecera de ZMQ
#    (para que pueda encontrar #include <zmq.h>)
target_include_directories(fs_wrapper PRIVATE ${ZMQ_INCLUDE_DIRS})

# 3. Decirle a CMake que enlace la biblioteca ZMQ
#    (equivalente a usar -lzmq al compilar)
target_link_libraries(fs_wrapper PRIVATE ${ZMQ_LIBRARIES})

# --- Opcional: Crear un objetivo de instalación ---
# (Esto te permite instalar el ejecutable con 'sudo make install')
install(TARGETS fs_wrapper DESTINATION bin)