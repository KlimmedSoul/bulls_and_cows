# Корневая сборка. Собирает ядро C++17 отдельно и подключает приложение Qt при BC_BUILD_UI.

cmake_minimum_required(VERSION 3.21)

project(BullsAndCows
        VERSION 0.1.0
        DESCRIPTION "Bulls and Cows game (C++17 core)"
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Флаг OFF оставляет библиотеку с правилами без зависимостей от Qt.
option(BC_BUILD_UI "Build the Qt6/QML application (requires Qt6)" ON)

add_library(bc_core STATIC
  src/core/rules.cpp
  src/core/score.cpp
  src/core/secret.cpp
  src/core/game.cpp
  src/core/match.cpp
  src/core/presets.cpp
  src/core/hint.cpp
  src/core/stats.cpp
  src/core/achievements.cpp
  src/core/pastuh.cpp)

# Приложение подключает заголовки ядра по путям вида core/game.hpp.
target_include_directories(bc_core
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>)

target_compile_features(bc_core PUBLIC cxx_std_17)

if(BC_BUILD_UI)
  find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2)
  qt_standard_project_setup(REQUIRES 6.5)
  add_subdirectory(app)
endif()
