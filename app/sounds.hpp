#pragma once

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QString>

// Громкость для aplay (он её не знает): wav из qrc распаковываются во temp с
// умножением 16-битных семплов на volume/100. Формат (22 050 Гц/16 бит/моно),
// заголовок и число семплов не меняются, переполнение клиппится. Каталог несёт
// громкость в имени — scaled-копии переиспользуются между запусками.
namespace sounds {

/// Семплы чанка 'data' в place; false — не RIFF/WAVE или нет 'data'
/// (звуки не пишем, приложение молчит — поведение как без распаковки).
inline bool scaleSamples(QByteArray& wav, int volume)
{
  if (!wav.startsWith("RIFF") || wav.mid(8, 4) != "WAVE")
    return false;
  qsizetype pos = 12;
  while (pos + 8 <= wav.size()) {
    const uchar* head = reinterpret_cast<const uchar*>(wav.constData()) + pos;
    const quint32 size = quint32(head[4]) | quint32(head[5]) << 8 |
                         quint32(head[6]) << 16 | quint32(head[7]) << 24;
    const qsizetype body = pos + 8;
    if (wav.mid(pos, 4) == "data") {
      // байты семплов ограничиваем фактическим размером файла и чётностью
      const qsizetype bytes =
          qMin<qsizetype>(qsizetype(size), wav.size() - body) & ~qsizetype(1);
      char* d = wav.data() + body;
      for (qsizetype i = 0; i < bytes; i += 2) {
        const qint16 s = static_cast<qint16>(
            quint16(quint8(d[i])) | quint16(quint8(d[i + 1])) << 8);
        int t = s * volume / 100;
        t = qBound(-32768, t, 32767);  // клиппинг (при volume ≤ 100 не срабатывает)
        d[i] = static_cast<char>(quint16(t) & 0xFF);
        d[i + 1] = static_cast<char>(quint16(t) >> 8);
      }
      return true;
    }
    pos = body + qsizetype(size) + (qsizetype(size) & 1);  // чанки выровнены
  }
  return false;
}

/// Каталог распакованных scaled-звуков под громкость (0..100); пустая строка —
/// тишина. Частичная распаковка прошлого запуска дописывается тем же вызовом.
inline QString scaledDir(int volume)
{
  const QString dir = QDir::tempPath() +
                      QStringLiteral("/bulls_and_cows-sounds-v%1").arg(volume);
  if (!QDir().mkpath(dir))
    return {};
  static const char* const kNames[] = {"click", "win", "lose", "achievement"};
  bool ready = true;
  for (const char* name : kNames)
    if (!QFileInfo::exists(dir + QLatin1Char('/') + QLatin1String(name) +
                           QStringLiteral(".wav")))
      ready = false;
  if (ready)
    return dir;  // копия этой громкости уже на диске — не перегенерируем
  for (const char* name : kNames) {
    QFile in(QStringLiteral(":/qt/qml/bulls_and_cows/qml/assets/sounds/%1.wav")
                 .arg(QLatin1String(name)));
    if (!in.open(QIODevice::ReadOnly))
      return {};
    QByteArray wav = in.readAll();
    if (!scaleSamples(wav, volume))
      return {};
    QFile out(dir + QLatin1Char('/') + QLatin1String(name) + QStringLiteral(".wav"));
    if (!out.open(QIODevice::WriteOnly) || out.write(wav) != wav.size())
      return {};
  }
  return dir;
}

}  // namespace sounds
