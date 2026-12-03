cmake_minimum_required(VERSION 3.21)

project(HospitalSys VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Sql)
qt_standard_project_setup()

qt_add_executable(HospitalSys WIN32
    main.cpp
    dbmanager.h        dbmanager.cpp
    logindialog.h      logindialog.cpp
    mainwindow.h       mainwindow.cpp
    welcomepage.h      welcomepage.cpp
    patientpage.h      patientpage.cpp
    patientdialog.h    patientdialog.cpp
    doctorpage.h       doctorpage.cpp
    departmentpage.h   departmentpage.cpp
    querypage.h        querypage.cpp
    historypage.h      historypage.cpp
    schemapage.h       schemapage.cpp
    delegates.h        delegates.cpp
)

target_link_libraries(HospitalSys PRIVATE Qt6::Widgets Qt6::Sql)

if (MINGW)
    target_compile_options(HospitalSys PRIVATE -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()
