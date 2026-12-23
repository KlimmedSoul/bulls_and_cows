// Подготовка звуков из ресурсов Qt. Для выбранной громкости создаёт копии WAV во временной папке.

#pragma once

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QString>
#include <QtEndian>
#include <algorithm>
#include <array>

namespace sounds {
  /*
    Игровые ресурсы используют 16-битные PCM-сэмплы. Меняем амплитуду в блоке data.
    Принимает WAV в памяти и процент громкости. Возвращает false, если подходящий блок не найден.
  */
  inline bool scaleSamples(QByteArray& wav, int volume) 
  {
    if (wav.size() < 12 || !wav.startsWith("RIFF") || wav.mid(8, 4) != "WAVE") 
    {
      return false;
    }

    qsizetype pos = 12;
    while (pos + 8 <= wav.size()) 
    {
      const auto* head = reinterpret_cast<const uchar*>(wav.constData() + pos);
      const quint32 chunkSize = qFromLittleEndian<quint32>(head + 4);
      const qsizetype body = pos + 8;

      if (wav.mid(pos, 4) == "data") 
      {
        const qsizetype available = qMax<qsizetype>(0, wav.size() - body);
        const qsizetype bytes = qMin<qsizetype>(chunkSize, available) & ~qsizetype(1);
        auto* samples = reinterpret_cast<uchar*>(wav.data() + body);

        for (qsizetype i = 0; i < bytes; i += 2) 
        {
          const qint16 sample = qFromLittleEndian<qint16>(samples + i);
          const int scaled = qBound(-32768, sample * volume / 100, 32767);
          qToLittleEndian<qint16>(static_cast<qint16>(scaled), samples + i);
        }
        return true;
      }

      pos = body + qsizetype(chunkSize) + (qsizetype(chunkSize) & 1);
    }

    return false;
  }

  /*
    У каждой громкости своя папка. Копии используются повторно.
    Читает WAV из ресурсов и сохраняет обработанные копии. Пустой путь сигнализирует об ошибке.
  */
  inline QString scaledDir(int volume) 
  {
    const QString dirPath =
        QStringLiteral("%1/bulls_and_cows-sounds-v%2").arg(QDir::tempPath()).arg(volume);

    if (!QDir().mkpath(dirPath)) 
    {
      return {};
    }

    static constexpr std::array kNames = {"click", "win", "lose", "achievement"};

    // Для каждого эффекта строим имя внутри папки текущей громкости.
    const auto targetFilePath = [&dirPath](const char* name) 
    {
      return QStringLiteral("%1/%2.wav").arg(dirPath, QLatin1String(name));
    };

    // Используем быстрый путь, если кэш содержит полный набор эффектов.
    const bool allCached = std::all_of(kNames.begin(), kNames.end(), [&](const char* name) {
      return QFileInfo::exists(targetFilePath(name));
    });

    if (allCached) 
    {
      return dirPath;
    }

    for (const char* name : kNames) 
    {
      QFile in(QStringLiteral(":/qt/qml/bulls_and_cows/qml/assets/sounds/%1.wav").arg(QLatin1String(name)));

      if (!in.open(QIODevice::ReadOnly)) 
      {
        return {};
      }

      QByteArray wav = in.readAll();
      if (!scaleSamples(wav, volume)) 
      {
        return {};
      }

      QSaveFile out(targetFilePath(name));
      if (!out.open(QIODevice::WriteOnly) || out.write(wav) != wav.size() || !out.commit()) 
      {
        return {};
      }
    }

    return dirPath;
  }
}