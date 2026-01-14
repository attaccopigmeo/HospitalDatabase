cmake_minimum_required(VERSION 3.16)
project(hospital_crud LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_PREFIX_PATH "$ENV{HOME}/Qt/6.10.1/macos")

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
)

qt_standard_project_setup()

add_executable(hospital_crud
    main.cpp
    mainwindow.cpp
    mainwindow.h
    dialogs/patientdialog.cpp
    dialogs/patientdialog.h
    dialogs/doctordialog.cpp
    dialogs/doctordialog.h
    dialogs/specialtydialog.cpp
    dialogs/specialtydialog.h
    dialogs/receptiondialog.cpp
    dialogs/receptiondialog.h
)

target_link_libraries(hospital_crud
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
)
