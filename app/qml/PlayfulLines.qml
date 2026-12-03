pragma Singleton
import QtQuick

// Таблица реплик пастуха: эмоция → список строк. v1 по решению заказчика
// 2026-12-03 — списки пустые, облачко показывается без текста; присланные
// строки вписываются сюда, правки вне этого файла не нужны.
// Индексы соответствуют bc::Emotion (0 Gloating, 1 Doubtful, 2 Angry,
// 3 Crying, 4 Mocking).
QtObject {
    // индекс последней прозвучавшей строки на эмоцию (без повтора подряд)
    property var lastIndex: [-1, -1, -1, -1, -1]

    property var lines: [
        [],  // Gloating
        [],  // Doubtful
        [],  // Angry
        [],  // Crying
        []   // Mocking
    ]

    // Случайная строка эмоции; пустой список — "" (облачко без текста).
    function pick(emotion) {
        const opts = lines[emotion]
        if (!opts || opts.length === 0)
            return ""
        let i = Math.floor(Math.random() * opts.length)
        if (opts.length > 1 && i === lastIndex[emotion])
            i = (i + 1) % opts.length
        lastIndex[emotion] = i
        return opts[i]
    }
}
