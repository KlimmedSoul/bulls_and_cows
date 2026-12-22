# Сборка интерфейса. Связывает ядро с Qt и включает QML, изображения и звуки в ресурсы приложения.

qt_policy(SET QTP0004 NEW)

# Заголовки QObject входят в цель, чтобы Qt обработал свойства, сигналы и регистрацию типов в QML.
qt_add_executable(bulls_and_cows MACOSX_BUNDLE WIN32
  main.cpp
  aplayprocess.hpp
  gamebridge.cpp
  gamebridge.hpp
  sounds.hpp
  statsstore.cpp
  statsstore.hpp)

target_link_libraries(bulls_and_cows PRIVATE bc_core Qt6::Quick Qt6::QuickControls2)

# У звука и реплик по одному экземпляру на движок QML.
set_source_files_properties(qml/AudioKit.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

set_source_files_properties(qml/PlayfulLines.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(bulls_and_cows
  URI bulls_and_cows
  VERSION 1.0
  OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml_modules/bulls_and_cows
  QML_FILES qml/Main.qml qml/Home.qml qml/ModeCard.qml qml/SetupPage.qml qml/GamePage.qml
            qml/ProgressPage.qml qml/SettingsPage.qml qml/ConfirmPopup.qml
            qml/HotseatSecretPage.qml qml/VeilPage.qml
            qml/AchievementToast.qml qml/AudioKit.qml
            qml/PlayfulLines.qml qml/Pastuh.qml qml/PastuhBubble.qml
  # WAV отмечают четыре события. click — нажатие, win — победа,
  # lose — поражение, achievement — получение достижения.
  RESOURCES qml/assets/logo.svg qml/assets/logo_dark.svg
            qml/assets/pastuh.svg qml/assets/pastuh_gloating.svg qml/assets/pastuh_doubtful.svg
            qml/assets/pastuh_angry.svg qml/assets/pastuh_crying.svg qml/assets/pastuh_mocking.svg
            qml/assets/sounds/click.wav qml/assets/sounds/win.wav
            qml/assets/sounds/lose.wav qml/assets/sounds/achievement.wav)

# В сборке с динамическим Qt плагины QML загружаются во время запуска.
if(QT6_IS_SHARED_LIBS_BUILD)
  set_property(TARGET bulls_and_cows PROPERTY QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
endif()
