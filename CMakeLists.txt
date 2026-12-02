cmake_minimum_required(VERSION 3.16)

project(BullsAndCows
        VERSION 0.1.0
        DESCRIPTION "Bulls and Cows game (C++17/Qt6)"
        LANGUAGES CXX)

# Единые требования к стандарту для всех целей проекта.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Игровое ядро: чистый C++17 без зависимостей от Qt. -------------------
# Следующий PR добавит Qt-исполняемый модуль (QML UI), например:
#   find_package(Qt6 REQUIRED COMPONENTS Base Quick)
#   add_subdirectory(app)
# который будет линковаться с bc_core и получит его include-пути транзитивно.
add_library(bc_core STATIC
  src/core/rules.cpp
  src/core/score.cpp
  src/core/secret.cpp
  src/core/feedback.cpp)

target_include_directories(bc_core
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>)

target_compile_features(bc_core PUBLIC cxx_std_17)

set_target_properties(bc_core PROPERTIES
  OUTPUT_NAME bc_core)
