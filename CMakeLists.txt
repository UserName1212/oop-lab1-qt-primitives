cmake_minimum_required(VERSION 3.16)

project(PrimitivesDiagramApp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Test)

set(CORE_SOURCES
    src/domain/ShapeType.cpp
    src/database/DatabaseManager.cpp
    src/graphics/PrimitiveItem.cpp
    src/graphics/RectangleItem.cpp
    src/graphics/EllipseItem.cpp
    src/graphics/PolygonItem.cpp
    src/graphics/ConnectionLineItem.cpp
    src/graphics/DiagramScene.cpp
    src/model/PrimitiveFilter.cpp
    src/model/ShapeCountDelegate.cpp
    src/ui/MainWindow.cpp
)

set(CORE_HEADERS
    src/domain/ShapeType.h
    src/domain/PrimitiveRecord.h
    src/database/DatabaseManager.h
    src/graphics/PrimitiveItem.h
    src/graphics/RectangleItem.h
    src/graphics/EllipseItem.h
    src/graphics/PolygonItem.h
    src/graphics/ConnectionLineItem.h
    src/graphics/DiagramScene.h
    src/model/PrimitiveFilter.h
    src/model/ShapeCountDelegate.h
    src/ui/MainWindow.h
)

add_library(oop_lab_core STATIC
    ${CORE_SOURCES}
    ${CORE_HEADERS}
)

target_include_directories(oop_lab_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(oop_lab_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
)

target_compile_options(oop_lab_core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_executable(${PROJECT_NAME}
    src/main.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    oop_lab_core
)

enable_testing()
add_subdirectory(tests)
