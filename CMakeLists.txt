cmake_minimum_required(VERSION 3.16)
project(audit_uk_qt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

add_executable(audit_uk
    main.cpp
    errors.cpp
    record.cpp
    storage.cpp
    auth.cpp
    processor.cpp
    ui_dialogs.cpp
    ui_analysis.cpp
    ui.cpp
)

target_link_libraries(audit_uk PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Network)
target_compile_options(audit_uk PRIVATE -Wall -Wextra)
