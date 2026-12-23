/*
  Адаптер запуска звука для QML. Передаёт путь к WAV внешнему проигрывателю aplay.
  Процесс запускается отдельно от игры, чтобы интерфейс продолжал отвечать.
*/

#pragma once

#include <QObject>
#include <QProcess>
#include <QtQmlIntegration>

class AplayProcess : public QObject
{
  Q_OBJECT
public:
  using QObject::QObject;
  QML_ELEMENT

  // Принимает путь к подготовленному WAV и запускает проигрыватель отдельно от игры.
  Q_INVOKABLE void playDetached(const QString &file) 
  {
    QProcess::startDetached(QStringLiteral("aplay"), {QStringLiteral("-q"), file});
  }
};
