/*
  Хранилище прогресса и настроек в stats.json.
  Файл содержит преобразование данных в JSON, загрузку с проверкой целостности и запись через QSaveFile.
*/

#include "statsstore.hpp"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <QtCore/QByteArray>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QSaveFile>
#include <QtCore/QString>
#include <QtCore/QStandardPaths>

namespace {

  using store::Settings;

  constexpr char kKey[] = "bc-local-stats-key-2026";

  // Добавляет строку JSON с кавычками и экранирует специальные и управляющие символы.
  void appendJsonString(const std::string& s, std::string& out) 
  {
    out += '"';
    for (const char c : s) 
    {
      const unsigned char u = static_cast<unsigned char>(c);
      switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
          if (u < 0x20) 
          {
            static const char kHex[] = "0123456789abcdef";
            out += "\\u00";
            out += kHex[u >> 4];
            out += kHex[u & 0x0F];
          } 
          else 
          {
            out += c;
          }
      }
    }

    out += '"';
  }

  /*
    Записываем историю, настройки и ачивки в постоянном порядке для совместимости сохранений.
    Преобразует профиль в значение поля data. Результат используется при записи и вычислении тега.
  */
  std::string canonicalData(const bc::Stats& stats, const Settings& settings) 
  {
    std::string out = "{\"achievements\":{";
    bool first = true;

    for (const auto& [id, date] : stats.achievements) 
    {
      if (!first) out += ',';

      first = false;
      appendJsonString(id, out);

      out += ':';
      appendJsonString(date, out);
    }

    out += "},\"counters\":{\"digitBullMask\":" +
           std::to_string(stats.counters.digitBullMask) +
           ",\"maxRoundAttempts\":" +
           std::to_string(static_cast<unsigned long long>(stats.counters.maxRoundAttempts)) +
           ",\"totalAttempts\":" +
           std::to_string(static_cast<unsigned long long>(stats.counters.totalAttempts)) +
           "},\"records\":[";

    for (std::size_t i = 0; i < stats.records.size(); ++i) 
    {
      const bc::GameRecord& r = stats.records[i];

      if (i > 0) out += ',';

      out += "{\"attempts\":" + std::to_string(r.attempts) + ",\"isoDate\":";
      appendJsonString(r.isoDate, out);

      out += ",\"mode\":";
      appendJsonString(r.mode, out);

      out += ",\"presetId\":";
      appendJsonString(r.presetId, out);

      out += ",\"settings\":";
      appendJsonString(r.settings, out);

      out += ",\"won\":";
      out += r.won ? "true" : "false";
      out += '}';
    }

    out += "],\"settings\":{\"fullscreen\":";
    out += settings.fullscreen ? "true" : "false";
    out += ",\"resolution\":";

    appendJsonString(settings.resolution, out);
    out += ",\"volume\":" + std::to_string(settings.volume) + "}}";

    return out;
  }

  // Внутреннее представление значений JSON, которые встречаются в сохранении.
  struct Json 
  {
    enum Type { Bool, Num, Str, Arr, Obj } type = Bool;
    bool boolean = false;
    double num = 0.0;
    std::string str;
    std::vector<Json> arr;
    std::vector<std::pair<std::string, Json>> obj;

    // Ищет поле среди пар ключ-значение. Возвращает nullptr, когда ключ отсутствует.
    const Json* find(const std::string& key) const 
    {
      for (const std::pair<std::string, Json>& kv : obj) 
      {
        if (kv.first == key) 
        {
          return &kv.second;
        }
      }
      return nullptr;
    }
  };

  // Разбор читает вложенные значения по мере продвижения по строке. Ошибки обрабатывает loadStats.
  class Parser 
  {
   public:
    // Забирает входную строку во владение. Курсор начинает чтение с первого байта.
    explicit Parser(std::string text) : t_(std::move(text)) {}

    // Продвигает курсор через пробельные символы между элементами.
    void skipWs() 
    {
      while (pos_ < t_.size() && std::isspace(static_cast<unsigned char>(t_[pos_]))) {
        ++pos_;
      }
    }

    // Возвращает следующий значимый символ без его потребления. Конец ввода считается ошибкой.
    char peek()
    {
      skipWs();
      if (pos_ >= t_.size()) throw std::runtime_error("json: eof");

      return t_[pos_];
    }

    // Проверяет ожидаемый символ и сдвигает курсор на один байт.
    void expect(char c) 
    {
      if (peek() != c) throw std::runtime_error("json: unexpected char");
      ++pos_;
    }

    // Проверяет, что после значения остались только пробелы.
    void expectEnd() 
    {
      skipWs();
      if (pos_ != t_.size()) throw std::runtime_error("json: trailing data");
    }

    // По первому символу выбирает разбор объекта, массива, строки, числа или логического значения.
    Json parseValue() 
    {
      Json v;
      switch (peek()) 
      {
        case '{':
          v.type = Json::Obj;
          parseObject(v.obj);
          break;

        case '[':
          v.type = Json::Arr;
          parseArray(v.arr);
          break;
      
        case '"':
          v.type = Json::Str;
          v.str = parseString();
          break;
      
        case 't':
        case 'f':
          v.type = Json::Bool;
          v.boolean = parseBool();
          break;

        case '-':
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
          v.type = Json::Num;
          v.num = parseNumber();
          break;
        default:
          throw std::runtime_error("json: unexpected value");
      }

      return v;
    }

    // Проверяет, что следующее значение начинается с кавычки. Используется для ключей и строковых полей.
    std::string parseStringValue() 
    {
      if (peek() != '"') throw std::runtime_error("json: string expected");

      return parseString();
    }
    
    /*
      Выделяет исходные байты одного значения, продвигая курсор до его конца.
      Так загрузчик проверяет то представление data, которое записано в файле.
    */
    std::string parseRawValue() 
    {
      skipWs();
      const std::size_t start = pos_;
    
      parseValue();
      return t_.substr(start, pos_ - start);
    }

   private:
    // Прочитывает пары ключ-значение между фигурными скобками, включая пустой объект.
    void parseObject(std::vector<std::pair<std::string, Json>>& out) 
    {
      expect('{');
      skipWs();

      if (pos_ < t_.size() && t_[pos_] == '}') 
      {
        ++pos_;
        return;
      }

      for (;;) 
      {
        std::string key = parseStringValue();
        expect(':');
        out.emplace_back(std::move(key), parseValue());

        switch (peek()) 
        {
          case ',': ++pos_; break;
          case '}': ++pos_; return;
          default: throw std::runtime_error("json: bad object");
        }
      }
    }

    // Прочитывает список значений между квадратными скобками, включая пустой массив.
    void parseArray(std::vector<Json>& out) 
    {
      expect('[');
      skipWs();

      if (pos_ < t_.size() && t_[pos_] == ']') 
      {
        ++pos_;
        return;
      }

      for (;;) 
      {
        out.push_back(parseValue());
        switch (peek()) 
        {
          case ',': ++pos_; break;
          case ']': ++pos_; return;
          default: throw std::runtime_error("json: bad array");
        }
      }
    }

    // Собирает строку до закрывающей кавычки и декодирует экранированные символы.
    std::string parseString() 
    {
      expect('"');
      std::string out;

      for (;;) 
      {
        if (pos_ >= t_.size()) throw std::runtime_error("json: unterminated string");
        const char c = t_[pos_++];

        if (c == '"') return out;

        if (c != '\\') 
        {
          out += c;
          continue;
        }

        if (pos_ >= t_.size()) throw std::runtime_error("json: bad escape");

        const char e = t_[pos_++];
        switch (e) 
        {
          case '"': out += '"'; break;
          case '\\': out += '\\'; break;
          case '/': out += '/'; break;
          case 'b': out += '\b'; break;
          case 'f': out += '\f'; break;
          case 'n': out += '\n'; break;
          case 'r': out += '\r'; break;
          case 't': out += '\t'; break;
          case 'u': appendUtf8(parseCodepoint(), out); break;
          default: throw std::runtime_error("json: bad escape");
        }
      }
    }

    // Считывает четыре шестнадцатеричные цифры Unicode-последовательности и двигает курсор.
    unsigned parseHex4() 
    {
      if (pos_ + 4 > t_.size()) 
      {
        throw std::runtime_error("json: bad \\u");
      }

      const std::string hex = t_.substr(pos_, 4);
      pos_ += 4;

      for (const char c : hex) 
      {
        if (!std::isxdigit(static_cast<unsigned char>(c))) 
        {
          throw std::runtime_error("json: bad \\u");
        }
      }
      return static_cast<unsigned>(std::strtoul(hex.c_str(), nullptr, 16));
    }


    // Получает Unicode-код. Подходящую пару UTF-16-суррогатов объединяет в одну кодовую точку.
    unsigned parseCodepoint() 
    {
      unsigned cp = parseHex4();
      if (cp >= 0xD800 && cp <= 0xDBFF && pos_ + 6 <= t_.size() && t_[pos_] == '\\' && t_[pos_ + 1] == 'u') 
      {
        const unsigned lo = parseHex4At(pos_ + 2);

        if (lo >= 0xDC00 && lo <= 0xDFFF) 
        {
          pos_ += 2;
          cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
        }
      }
      return cp;

    }

    // Просматривает четыре цифры по указанной позиции без изменения основного курсора.
    unsigned parseHex4At(std::size_t at) 
    {
      const std::string hex = t_.substr(at, 4);
      for (const char c : hex) 
      {
        if (!std::isxdigit(static_cast<unsigned char>(c))) 
        {
          throw std::runtime_error("json: bad \\u");
        }
      }
      return static_cast<unsigned>(std::strtoul(hex.c_str(), nullptr, 16));
    }


    // Добавляет кодовую точку в выходную строку в кодировке UTF-8.
    static void appendUtf8(unsigned cp, std::string& out) 
    {
      if (cp < 0x80) 
      {
        out += static_cast<char>(cp);
      } 
      else if (cp < 0x800) 
      {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
      } 
      else if (cp < 0x10000) 
      {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
      } 
      else 
      {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
      }
    }

    // Распознаёт литерал true или false и продвигает курсор после слова.
    bool parseBool() 
    {
      if (t_.compare(pos_, 4, "true") == 0) 
      {
        pos_ += 4;
        return true;
      }

      if (t_.compare(pos_, 5, "false") == 0) 
      {
        pos_ += 5;
        return false;
      }

      throw std::runtime_error("json: bad literal");
    }
    /*
      Собирает текст числового значения и преобразует его через std::stod.
      Ограничения для отдельных полей проверяются при чтении профиля.
    */
    double parseNumber() 
    {
      const std::size_t start = pos_;
      while (pos_ < t_.size() && (std::isdigit(static_cast<unsigned char>(t_[pos_])) ||
             t_[pos_] == '-' || t_[pos_] == '+' || t_[pos_] == '.' ||
             t_[pos_] == 'e' || t_[pos_] == 'E')) 
      {
        ++pos_;
      }
      return std::stod(t_.substr(start, pos_ - start));
    }


    std::string t_;
    std::size_t pos_ = 0;
  };

  struct Envelope 
  {
    std::string dataRaw;
    std::string sig;
  };

  // Разбирает внешние поля data и sig. Возвращает исходный фрагмент данных и сохранённый тег.
  Envelope parseEnvelope(const std::string& text) 
  {
    Parser p(text);
    p.expect('{');
    Envelope e;

    for (int i = 0; i < 2; ++i) 
    {
      const std::string key = p.parseStringValue();
      p.expect(':');

      if (key == "data") 
      {
        e.dataRaw = p.parseRawValue();
      } 
      else if (key == "sig") 
      {
        e.sig = p.parseStringValue();
      } 
      else 
      {
        throw std::runtime_error("json: unknown envelope field");
      }

      if (i == 0) 
      {
        p.expect(',');
      }
    }

    p.expect('}');
    p.expectEnd();

    if (e.dataRaw.empty() || e.sig.empty()) throw std::runtime_error("json: incomplete envelope");

    return e;
  }

  // Возвращает обязательное строковое поле. При отсутствии или неверном типе сообщает об ошибке.
  const std::string& strField(const Json& o, const std::string& key) 
  {
    const Json* v = o.find(key);

    if (!v || v->type != Json::Str) throw std::runtime_error("json: bad field");

    return v->str;
  }

  // Читает счётчик. Проверяет, что значение является конечным неотрицательным целым числом.
  unsigned uintField(const Json& o, const std::string& key) 
  {
    const Json* v = o.find(key);
    if (!v || v->type != Json::Num || v->num < 0.0 || !std::isfinite(v->num) ||
        std::floor(v->num) != v->num) 
    {
      throw std::runtime_error("json: bad counter field");
    }
    return static_cast<unsigned>(v->num);
  }


  // Проверяет строковый формат ширина x высота. Допустимые пресеты выбираются в GameBridge.
  bool isResolutionStr(const std::string& s) {
    const std::size_t x = s.find('x');
    if (x == std::string::npos || x == 0 || x + 1 >= s.size()) return false;

    // Применяем одинаковое ограничение в четыре цифры к ширине и высоте.
    const auto digits = [](std::string_view p) 
    {
      if (p.size() > 4) 
      {
        return false;
      }

      for (const char c : p) 
      {
        if (!std::isdigit(static_cast<unsigned char>(c))) 
        {
          return false;
        }
      }
      return true;
    };

    return digits(std::string_view(s).substr(0, x)) && digits(std::string_view(s).substr(x + 1));
  }
  
  /*
    Отдельные отсутствующие или неверные настройки оставляют значения по умолчанию.
    Загружает по отдельности громкость 0-100, разрешение и логический флаг полноэкранного режима.
  */
  Settings parseSettings(const Json& root) 
  {
    Settings s;
    const Json* st = root.find("settings");

    if (!st || st->type != Json::Obj) 
    {
      return s;
    }

    const Json* v = st->find("volume");

    if (v && v->type == Json::Num && std::isfinite(v->num) &&
        std::floor(v->num) == v->num && v->num >= 0.0 && v->num <= 100.0) 
    {
      s.volume = static_cast<int>(v->num);
    }

    v = st->find("resolution");
    if (v && v->type == Json::Str && isResolutionStr(v->str)) 
    {
      s.resolution = v->str;
    }

    v = st->find("fullscreen");
    if (v && v->type == Json::Bool) 
    {
      s.fullscreen = v->boolean;
    }

    return s;
  }

  /*
    В истории обязательны записи партий. В старых сохранениях достижения и счётчики могут отсутствовать.
    Создаёт структуры истории и ачивок из проверенного data и заполняет настройки.
  */
  bc::Stats parseStats(const std::string& dataRaw, Settings& settings) 
  {
    Parser p(dataRaw);
    const Json root = p.parseValue();

    p.expectEnd();
    const Json* recs = root.find("records");

    if (!recs || recs->type != Json::Arr) 
    {
      throw std::runtime_error("json: no records");
    }

    bc::Stats stats;
    const Json* ach = root.find("achievements");

    if (ach) 
    {
      if (ach->type != Json::Obj) 
      {
        throw std::runtime_error("json: bad achievements");
      }

      for (const std::pair<std::string, Json>& kv : ach->obj) 
      {
        if (kv.second.type != Json::Str) 
        {
          throw std::runtime_error("json: bad achievement field");
        }

        stats.achievements[kv.first] = kv.second.str;
      }
    }
    const Json* cnt = root.find("counters");

    if (cnt) 
    {
      if (cnt->type != Json::Obj) 
      {
        throw std::runtime_error("json: bad counters");
      }

      stats.counters.digitBullMask = uintField(*cnt, "digitBullMask");
      stats.counters.maxRoundAttempts = static_cast<int>(uintField(*cnt, "maxRoundAttempts"));
      stats.counters.totalAttempts = static_cast<int>(uintField(*cnt, "totalAttempts"));
    }

    settings = parseSettings(root);
    for (const Json& r : recs->arr) 
    {
      if (r.type != Json::Obj) 
      {
        throw std::runtime_error("json: bad record");
      }

      const Json* won = r.find("won");
      const Json* att = r.find("attempts");

      if (!won || won->type != Json::Bool || !att || att->type != Json::Num ||
          att->num < 0.0 || !std::isfinite(att->num) ||
          std::floor(att->num) != att->num) 
      {
        throw std::runtime_error("json: bad record fields");
      }
      bc::GameRecord rec;

      rec.mode = strField(r, "mode");
      rec.presetId = strField(r, "presetId");
      rec.settings = strField(r, "settings");
      rec.isoDate = strField(r, "isoDate");
      rec.won = won->boolean;
      rec.attempts = static_cast<int>(att->num);
      stats.records.push_back(std::move(rec));
    }

    return stats;
  }


  // Возвращает шестнадцатеричное представление HMAC-SHA256 для проверки целостности данных сохранения.
  QByteArray hmacHex(const QByteArray& data) {
    static_assert(sizeof(kKey) - 1 <= 64, "ключ HMAC не длиннее блока sha256");
    QByteArray key(kKey, sizeof(kKey) - 1);
    QByteArray ipad(64, char(0x36));
    QByteArray opad(64, char(0x5c));

    for (qsizetype i = 0; i < key.size(); ++i) {
      ipad[i] = static_cast<char>(static_cast<quint8>(ipad[i]) ^ static_cast<quint8>(key[i]));
      opad[i] = static_cast<char>(static_cast<quint8>(opad[i]) ^ static_cast<quint8>(key[i]));
    }
    const QByteArray inner = QCryptographicHash::hash(ipad + data, QCryptographicHash::Sha256);

    return QCryptographicHash::hash(opad + inner, QCryptographicHash::Sha256).toHex();
  }

}

namespace store {
  /*
    BC_STATS_PATH позволяет выбрать отдельный файл для запуска или проверки игры.
    По умолчанию использует каталог данных приложения, предоставленный QStandardPaths.
  */
  std::string statsFilePath() 
  {
    const QByteArray env = qgetenv("BC_STATS_PATH");
    if (!env.isEmpty()) return env.toStdString();

    return (QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/stats.json")) .toStdString();
  }

  /*
    Отсутствие файла означает первый запуск. Ошибка чтения или проверки помечает сохранение как неверное.
    Проверяет внешнюю структуру и целостность перед заполнением прикладных данных.
    При ошибке возвращает состояние, которое интерфейс предлагает явно сбросить.
  */
  LoadResult loadStats() 
  {
    LoadResult r;
    QFile f(QString::fromStdString(statsFilePath()));

    if (!f.exists()) return r;

    if (!f.open(QIODevice::ReadOnly)) 
    {
      r.invalid = true;

      return r;
    }

    const std::string text = f.readAll().toStdString();

    try 
    {
      const Envelope e = parseEnvelope(text);
      const QByteArray data(e.dataRaw.data(), static_cast<qsizetype>(e.dataRaw.size()));

      if (hmacHex(data).toStdString() != e.sig) throw std::runtime_error("stats: bad signature");

      r.stats = parseStats(e.dataRaw, r.settings);
    } 
    catch (const std::exception&) 
    {
      r.stats = bc::Stats{};
      r.invalid = true;
    }

    return r;
  }
  
  /*
    Создаёт каталог профиля и записывает весь JSON через QSaveFile.
    Результат true подтверждает, что запись целиком зафиксирована на диске.
  */
  bool saveStats(const bc::Stats& stats, const Settings& settings) 
  {
    const std::string data = canonicalData(stats, settings);
    const QByteArray dataBa(data.data(), static_cast<qsizetype>(data.size()));
    const std::string body = "{\"data\":" + data + ",\"sig\":\"" + hmacHex(dataBa).toStdString() + "\"}";
    const QString path = QString::fromStdString(statsFilePath());

    if (!QDir().mkpath(QFileInfo(path).absolutePath())) 
    {
      return false;
    }

    // QSaveFile заменяет прежний файл только после успешной записи и commit().
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) 
    {
      return false;
    }

    const QByteArray contents(body.data(), static_cast<qsizetype>(body.size()));
    if (file.write(contents) != contents.size()) 
    {
      return false;
    }
    
    return file.commit();
  }

}
