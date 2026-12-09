#include <string.h>

#include "case.h"
#include "twin.h"

// Разбор 0x00819CC6 — чтение кривой по ключу с памятью на один запрос.
//
// Функция чистая: и курсор, и таблица целиком лежат в памяти стенда, наружу
// она не ходит и глобалей не пишет. Поэтому сверяется здесь целиком.
//
// Проверяется четыре вещи. Первая — кеш: равный ключ обязан вернуть прежний
// ответ, не тронув ничего. Вторая — зажим: ключи берутся и за обеими
// границами, и ровно на них. Третья — ветвь шага: ровно 1.0 идёт прямым
// индексом, всё остальное — интерполяцией, и не-число в шаге тоже должно
// уходить в интерполяцию (маска 0x44 оставляет на прямой ветви одно «равно»).
// Четвёртая, ради которой набор и подобран, — округление: `fst` посреди
// выражения кладёт в память узкую копию, а считает дальше по широкой, и шаги
// вроде 0.3 и 1.0000001 разводят эти два значения в последнем разряде;
// `fistp` же округляет к ближайшему, поэтому среди элементов есть пары,
// дающие дробную часть ровно в половину.

namespace nfs::audio {
int SNDAEMSI_updatetable(void* cursor);
}  // namespace nfs::audio

namespace {

struct Table {
    unsigned char  kind;      // +0x00
    unsigned char  pad;       // +0x01
    unsigned short count;     // +0x02
    int            lower;     // +0x04
    int            upper;     // +0x08
    float          step;      // +0x0c
    unsigned char  data[256];  // +0x10
};

struct Cursor {
    Table* table;      // +0x00
    int    last;       // +0x04
    int    cached;     // +0x08
    int    requested;  // +0x0c
};

// Значения элементов подобраны так, чтобы соседи давали и целые разности, и
// разности нечётные: на шаге 0.5 дробная часть выходит ровно в половину, и
// ответ решает режим округления, а не запись выражения.
const int kElements[16] = {0,  1,  -1, 7,  -8, 100, -100, 3,
                           15, -3, 32, -7, 5,  -5,  1,    -1};

// Индекс у интерполирующей ветви ничем не ограничен сверху: он приходит из
// `fistp` над произведением смещения на шаг, и оригинал читает по нему как
// есть. Поэтому набор шагов подобран так, чтобы при смещении до семи индекс
// оставался внутри массива, а массив взят с запасом на шестьдесят четыре
// элемента. Не-число и отрицательный шаг сюда не идут по той же причине:
// `fistp` от не-числа даёт 0x80000000, оригинал читает по нему дикий адрес и
// падает -- это его настоящее свойство, а не расхождение, и проверять на нём
// нечего.

void Fill(Table& table, unsigned char kind, unsigned short count, int lower,
          int upper, float step) {
    memset(&table, 0, sizeof table);
    table.kind = kind;
    table.count = count;
    table.lower = lower;
    table.upper = upper;
    table.step = step;
    for (unsigned index = 0; index < 64; ++index) {
        if (kind == 2) {
            reinterpret_cast<short*>(table.data)[index] =
                static_cast<short>(kElements[index & 15] + static_cast<int>(index));
        } else if (kind == 1) {
            reinterpret_cast<signed char*>(table.data)[index] =
                static_cast<signed char>(kElements[index & 15] +
                                         static_cast<int>(index));
        } else {
            reinterpret_cast<int*>(table.data)[index] =
                kElements[index & 15] + static_cast<int>(index);
        }
    }
}

int CurveTableCase() {
    using Fn = int(void*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x00819cc6u);

    const unsigned char kinds[] = {1, 2, 4, 0};
    const float steps[] = {1.0f, 0.5f,  0.25f, 0.3f, 3.0f,
                           1.0000001f, 0.9999999f, 0.0f, 0.125f, 2.5f,
                           7.0f, 0.7f, 1.5f};

    int mismatches = 0;
    for (unsigned kindIndex = 0; kindIndex < 4; ++kindIndex) {
        for (unsigned stepIndex = 0;
             stepIndex < sizeof steps / sizeof steps[0]; ++stepIndex) {
            for (int key = -4; key <= 12; ++key) {
                Table ourTable;
                Table theirTable;
                Fill(ourTable, kinds[kindIndex], 8, 0, 7, steps[stepIndex]);
                Fill(theirTable, kinds[kindIndex], 8, 0, 7, steps[stepIndex]);

                Cursor ours = {&ourTable, key + 1, 0x5a5a5a, key};
                Cursor them = {&theirTable, key + 1, 0x5a5a5a, key};

                const int ourAnswer = nfs::audio::SNDAEMSI_updatetable(&ours);
                const int theirAnswer = theirs(&them);

                char what[96];
                const char* const shape = "kind %u шаг %u ключ %d";
                __builtin_snprintf(what, sizeof what, shape,
                                   static_cast<unsigned>(kinds[kindIndex]),
                                   stepIndex, key);

                mismatches += nfs::diff::CompareWords(what, &ourAnswer,
                                                      &theirAnswer,
                                                      sizeof ourAnswer);
                mismatches += nfs::diff::CompareWords(
                    what, &ours.last, &them.last, 2 * sizeof(int));
                mismatches += nfs::diff::CompareWords(
                    what, ourTable.data, theirTable.data, sizeof ourTable.data);
            }
        }
    }

    // Тот же запрос второй раз: ответ обязан прийти из кеша, а не пересчётом.
    for (int key = 0; key <= 7; ++key) {
        Table ourTable;
        Table theirTable;
        Fill(ourTable, 2, 8, 0, 7, 0.3f);
        Fill(theirTable, 2, 8, 0, 7, 0.3f);

        Cursor ours = {&ourTable, key, 0x77777777, key};
        Cursor them = {&theirTable, key, 0x77777777, key};

        const int ourAnswer = nfs::audio::SNDAEMSI_updatetable(&ours);
        const int theirAnswer = theirs(&them);
        mismatches += nfs::diff::CompareWords("кеш", &ourAnswer, &theirAnswer,
                                              sizeof ourAnswer);
        mismatches += nfs::diff::CompareWords("кеш", &ours.last, &them.last,
                                              2 * sizeof(int));
    }

    // Пустая таблица: сосед считается от нуля элементов и выходит -1, и
    // оригинал читает по нему так же, как по любому другому индексу.
    for (int key = 0; key <= 2; ++key) {
        Table ourTable;
        Table theirTable;
        Fill(ourTable, 4, 0, 0, 7, 0.5f);
        Fill(theirTable, 4, 0, 0, 7, 0.5f);

        Cursor ours = {&ourTable, key + 1, 0, key};
        Cursor them = {&theirTable, key + 1, 0, key};

        const int ourAnswer = nfs::audio::SNDAEMSI_updatetable(&ours);
        const int theirAnswer = theirs(&them);
        mismatches += nfs::diff::CompareWords("пустая", &ourAnswer,
                                              &theirAnswer, sizeof ourAnswer);
    }

    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x00819cc6, "SNDAEMSI_updatetable", CurveTableCase);
