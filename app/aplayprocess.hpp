/*
  Адаптер запуска звука для QML. Передаёт путь к WAV внешнему проигрывателю aplay.
  Процесс запускается отдельно от игры, чтобы интерфейс продолжал отвечать.
*/

#pragma once

#include <QProcess>
#include <QtQmlIntegration>

class AplayProcess : public QProcess 
{
  Q_OBJECT
public:
  using QProcess::QProcess;
  QML_ELEMENT

  Q_INVOKABLE void playDetached(const QString &file) 
  {
    startDetached(QStringLiteral("aplay"), {QStringLiteral("-q"), file});
    deleteLater();
  }
};
