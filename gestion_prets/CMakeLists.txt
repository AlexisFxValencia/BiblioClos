cmake_minimum_required(VERSION 3.5)

project(BiblioManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Activation automatique des outils Qt (MOC, UIC, RCC)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt5 COMPONENTS Widgets REQUIRED)

add_executable(BiblioManager
    main.cpp
    mainwindow.cpp
    mainwindow.h
)

target_link_libraries(BiblioManager PRIVATE Qt5::Widgets)
