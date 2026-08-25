cmake_minimum_required(VERSION 3.10)
project(serverModem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Собираем все .cpp файлы в текущей директории
file(GLOB SOURCES "src/*.cpp")

add_executable(serverModem ${SOURCES})
