#pragma once

#include <QProcess>
#include <QtQmlIntegration>

// AudioKit — чистый QML, а запускать процессы умеет только C++. Штатный
// QProcess для QML невидим (ни свойств, ни методов через meta не выставлено),
// поэтому наружу отдаётся ровно один метод. Мост к звуку отношения не имеет
// и не тронут.
class AplayProcess : public QProcess {
  Q_OBJECT
public:
  using QProcess::QProcess;
  QML_ELEMENT

  // 'aplay -q <файл>' отсоединённым процессом: fire-and-forget, слушать его
  // не нужно; объект сразу себя уничтожает. Ошибки (нет звуковой карты, нет
  // aplay) игнорируются — тишина штатный случай.
  Q_INVOKABLE void playDetached(const QString &file) {
    startDetached(QStringLiteral("aplay"), {QStringLiteral("-q"), file});
    deleteLater();
  }
};
