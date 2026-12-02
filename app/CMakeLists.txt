qt_add_executable(bulls_and_cows MACOSX_BUNDLE WIN32 main.cpp)

target_link_libraries(bulls_and_cows PRIVATE bc_core Qt6::Quick Qt6::QuickControls2)

# OUTPUT_DIRECTORY уводит служебную директорию модуля (qmldir/qmltypes) из
# app/ — иначе она коллидирует с одноимённым исполняемым файлом.
qt_add_qml_module(bulls_and_cows
  URI bulls_and_cows
  VERSION 1.0
  OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml_modules/bulls_and_cows
  QML_FILES qml/Main.qml)
