# Main.qml живёт в qml/ — без QTP0004 CMake warn'ит про ресурсный путь.
qt_policy(SET QTP0004 NEW)

# gamebridge.hpp в исходниках — qmltyperegistrar сканирует заголовки таргета
# и подхватывает QML_ELEMENT (без этого QML_ELEMENT не регистрируется).
qt_add_executable(bulls_and_cows MACOSX_BUNDLE WIN32
  main.cpp
  aplayprocess.hpp
  gamebridge.cpp
  gamebridge.hpp
  sounds.hpp
  statsstore.cpp
  statsstore.hpp)

target_link_libraries(bulls_and_cows PRIVATE bc_core Qt6::Quick Qt6::QuickControls2)

# AudioKit — единственная точка звука, доступна остальным файлам модуля как
# синглтон.
set_source_files_properties(qml/AudioKit.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# PlayfulLines — таблица реплик пастуха, тоже синглтон (общий lastIndex на сессию).
set_source_files_properties(qml/PlayfulLines.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# OUTPUT_DIRECTORY уводит служебную директорию модуля (qmldir/qmltypes) из
# app/ — иначе она коллидирует с одноимённым исполняемым файлом.
qt_add_qml_module(bulls_and_cows
  URI bulls_and_cows
  VERSION 1.0
  OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml_modules/bulls_and_cows
  QML_FILES qml/Main.qml qml/Home.qml qml/ModeCard.qml qml/SetupPage.qml qml/GamePage.qml
            qml/ProgressPage.qml qml/SettingsPage.qml qml/ConfirmPopup.qml
            qml/HotseatSecretPage.qml qml/VeilPage.qml
            qml/AchievementToast.qml qml/AudioKit.qml
            qml/PlayfulLines.qml qml/Pastuh.qml qml/PastuhBubble.qml
  RESOURCES qml/assets/logo.svg qml/assets/logo_dark.svg
            qml/assets/pastuh.svg qml/assets/pastuh_gloating.svg qml/assets/pastuh_doubtful.svg
            qml/assets/pastuh_angry.svg qml/assets/pastuh_crying.svg qml/assets/pastuh_mocking.svg
            qml/assets/sounds/click.wav qml/assets/sounds/win.wav
            qml/assets/sounds/lose.wav qml/assets/sounds/achievement.wav)

# Варнинг об отсутствующих plugin-таргетах — болячка дистрибутивного shared Qt;
# в shared-сборке QML-плагины подгружаются динамически, а в статической скан
# нужен, поэтому подавление только при shared.
if(QT6_IS_SHARED_LIBS_BUILD)
  set_property(TARGET bulls_and_cows PROPERTY QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
endif()
