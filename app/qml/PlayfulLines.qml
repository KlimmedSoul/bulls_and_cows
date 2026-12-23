// Таблица реплик пастуха по эмоциям. Пустая группа оставляет облачко без текста.

pragma Singleton
import QtQuick

QtObject {
    property var lastIndex: [-1, -1, -1, -1, -1]

    property var lines: [
        [],  // Gloating
        [],  // Doubtful
        [],  // Angry
        [],  // Crying
        []   // Mocking
    ]

    // Возвращает случайную строку заданной эмоции. При нескольких вариантах избегает немедленного повтора.
    function pick(emotion) 
    {
        const opts = lines[emotion]
        
        if (!opts || opts.length === 0) return ""

        let i = Math.floor(Math.random() * opts.length)

        if (opts.length > 1 && i === lastIndex[emotion]) i = (i + 1) % opts.length

        lastIndex[emotion] = i
        return opts[i]
    }
}
