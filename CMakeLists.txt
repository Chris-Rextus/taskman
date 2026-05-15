cmake_minimum_required(VERSION 3.25)
project(taskman VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

add_executable(taskman
    src/main.cpp
    src/db/Database.cpp
    src/db/TaskRepository.cpp
    src/core/DateHelper.cpp
    src/ui/MainWindow.cpp
    src/ui/TaskCard.cpp
    src/ui/NewTaskDialog.cpp
)

target_link_libraries(taskman PRIVATE Qt6::Widgets Qt6::Sql)
target_include_directories(taskman PRIVATE src)