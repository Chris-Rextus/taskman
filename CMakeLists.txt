cmake_minimum_required(VERSION 3.25)
project(taskman VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

add_executable(taskman
    src/main.cpp
    src/model/Task.h
    src/model/Note.h
    src/db/Database.h       src/db/Database.cpp
    src/db/TaskRepository.h src/db/TaskRepository.cpp
    src/db/NoteRepository.h src/db/NoteRepository.cpp
    src/core/DateHelper.h   src/core/DateHelper.cpp
    src/ui/MainWindow.h     src/ui/MainWindow.cpp
    src/ui/TaskCard.h       src/ui/TaskCard.cpp
    src/ui/NoteCard.h       src/ui/NoteCard.cpp
    src/ui/NoteDialog.h     src/ui/NoteDialog.cpp
    src/ui/NotesView.h      src/ui/NotesView.cpp
    src/ui/NewTaskDialog.h  src/ui/NewTaskDialog.cpp
    src/ui/HistoryView.h    src/ui/HistoryView.cpp
    src/ui/SettingsDialog.h src/ui/SettingsDialog.cpp
    src/ui/StatsView.h      src/ui/StatsView.cpp
)

target_link_libraries(taskman PRIVATE Qt6::Widgets Qt6::Sql)

target_include_directories(taskman PRIVATE src)