cmake_minimum_required(VERSION 3.16)

project(surface3d VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(surface3d
    decision_module.cpp
    entrypoint.cpp
    logic.c
    main.cpp
    mainwindow.cpp
    matrix.c
    viewport.cpp
    app_context.h
    decision_module.h
    surface_data.h
    matrix.h
    mainwindow.h
    realspinbox.h
    viewport.h
    mainwindow.ui)

target_link_libraries(surface3d PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(UNIX)
    target_link_libraries(surface3d PRIVATE m)
endif()
