cmake_minimum_required(VERSION .)
project(MyProject)

# Añadir la ruta de inclusión
target_include_directories(MyTarget PRIVATE ${CMAKE_SOURCE_DIR}/Processing)

# Añadir los archivos fuente
add_executable(MyTarget main.cpp Trigger.h MidiEngine.cpp)
