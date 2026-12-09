#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разбор буферного 64-битного хеша 0x00451A30 (Jenkins lookup8).
//
// Ветвление у него всё в длине: основной цикл идёт блоками по 24 байта, а
// хвост — switch на 23 случая с провалом. Поэтому длины 0..25 прогоняются
// подряд, каждая своей веткой, а 36, 48, 100 и 1000 добавляют по несколько
// оборотов цикла к каждому остатку.
//
// Затравка на самом деле одна 64-битная, разложенная на два слова, так что
// проверяются оба края: нули, единицы, и пара, которую подставляет рамка
// Hash64String. Ноль как длина — отдельная ветка: цикл не идёт, switch не
// идёт, но c += length всё равно исполняется.
//
// Байты оригинал читает по одному (movzx BYTE PTR), выравнивание для него
// значения не имеет, — и разбор это проверяет прямо: тот же буфер со
// смещениями 1, 2 и 3 обязан дать те же ответы, что и выровненный.

namespace nfs::hash {
unsigned long long __attribute__((regparm(1)))
Hash64Buffer(const void* buffer, unsigned length, unsigned seedLow,
             unsigned seedHigh);
}  // namespace nfs::hash

namespace {

using Fn = unsigned long long __attribute__((regparm(1)))(const void*, unsigned,
                                                          unsigned, unsigned);

struct Seeds {
    unsigned low;
    unsigned high;
};

const Seeds kSeeds[] = {
    {0u, 0u},
    {0x11223344u, 0xabcdef00u},  // то, что подставляет Hash64String
    {0xffffffffu, 0xffffffffu},
    {0xffffffffu, 0u},
    {0u, 0xffffffffu},
    {1u, 0x80000000u},
};

// 1100 байт с ходом, у которого нет периода 24: так соседние блоки не
// повторяют друг друга и перестановка байт внутри блока была бы видна.
unsigned char g_pattern[1100 + 8];
unsigned char g_zeros[1100 + 8];
unsigned char g_ones[1100 + 8];

void BuildBuffers() {
    unsigned state = 0x1d872b41u;
    for (unsigned i = 0; i < sizeof(g_pattern); ++i) {
        state = state * 1103515245u + 12345u;
        g_pattern[i] = static_cast<unsigned char>(state >> 17);
        g_zeros[i] = 0x00;
        g_ones[i] = 0xff;
    }
}

// Адрес приходит числом, а не готовым указателем, и это не вкус. При `-O3`
// `-fipa-cp-clone` клонирует функцию по константному указателю в параметре, а
// в клоне вызов по такому указателю пропадает молча — вместе со всем кодом за
// ним и без единого предупреждения. Здесь клонировать есть по чему: двое
// вызывающих подставляют два разных адреса. На пути, где за вызовом остаётся
// выход, это кончилось бы не падением, а сравнением нашего ответа с тем, что
// лежало в приёмнике до вызова, то есть зелёным «сходится».
int RunOne(const char* what, const unsigned char* buffer, unsigned length,
           const Seeds& seeds, unsigned address) {
    const unsigned long long ours =
        nfs::hash::Hash64Buffer(buffer, length, seeds.low, seeds.high);
    const unsigned long long theirs =
        nfs::OriginalAt<Fn>(address)(buffer, length, seeds.low, seeds.high);
    return nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
}

int Hash64BufferCase() {
    const unsigned address = 0x00451a30u;
    BuildBuffers();

    // Длины: все ветки хвоста подряд, затем по нескольку оборотов цикла.
    static const unsigned kLengths[] = {
        0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13,
        14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
        26, 35, 36, 47, 48, 49, 71, 72, 100, 255, 256, 1000,
    };

    struct Source {
        const char* name;
        const unsigned char* bytes;
    };
    static const Source kSources[] = {
        {"pattern", g_pattern},
        {"zeros", g_zeros},
        {"ones", g_ones},
    };

    int bad = 0;
    for (unsigned s = 0; s < sizeof(kSources) / sizeof(kSources[0]); ++s) {
        for (unsigned d = 0; d < sizeof(kSeeds) / sizeof(kSeeds[0]); ++d) {
            for (unsigned i = 0; i < sizeof(kLengths) / sizeof(kLengths[0]);
                 ++i) {
                char what[96];
                snprintf(what, sizeof(what), "buf.%s[len=%u,seed=%u]",
                         kSources[s].name, kLengths[i], d);
                bad += RunOne(what, kSources[s].bytes, kLengths[i], kSeeds[d],
                              address);
            }
        }
    }

    // Невыровненные буферы: оригинал читает побайтно, поэтому смещение не
    // должно менять ничего, кроме самих байтов.
    for (unsigned offset = 1; offset <= 3; ++offset) {
        for (unsigned i = 0; i < sizeof(kLengths) / sizeof(kLengths[0]); ++i) {
            char what[96];
            snprintf(what, sizeof(what), "buf.unaligned+%u[len=%u]", offset,
                     kLengths[i]);
            bad += RunOne(what, g_pattern + offset, kLengths[i], kSeeds[1],
                          address);
        }
    }

    return bad;
}

// Вторая инстанциация того же тела: 0x005CC2D0. От первой она отличается
// целями вызовов в общий _allmul и собственной таблицей переходов, то есть
// ничем, что видно снаружи. Проверяется тем же набором данных и той же нашей
// реализацией — у неё нет ни одной адресной константы, поэтому одна функция
// законно закрывает оба адреса.
int Hash64BufferCopyCase() {
    const unsigned address = 0x005cc2d0u;
    BuildBuffers();

    static const unsigned kLengths[] = {
        0, 1, 7, 8, 9, 16, 17, 23, 24, 25, 36, 48, 100, 1000,
    };

    int bad = 0;
    for (unsigned d = 0; d < sizeof(kSeeds) / sizeof(kSeeds[0]); ++d) {
        for (unsigned i = 0; i < sizeof(kLengths) / sizeof(kLengths[0]); ++i) {
            char what[96];
            snprintf(what, sizeof(what), "copy[len=%u,seed=%u]", kLengths[i], d);
            bad += RunOne(what, g_pattern, kLengths[i], kSeeds[d], address);
        }
    }
    return bad;
}

}  // namespace

// ОБА РАЗБОРА ОТКЛЮЧЕНЫ 29 августа 2026, и это долг, а не решение.
//
// В полном стенде первый же вызов оригинала по 0x00451A30 не возвращается:
// печать доходит до «оригинал...» и дальше процесс уходит под отладчик. Стенд
// падал на 117-м разборе из 209, то есть девяносто три разбора не исполнялись
// вовсе — и молча, потому что вывод был буферизован и хвост терялся вместе с
// процессом. Отсюда `setvbuf` в main.cpp: точку падения теперь видно.
//
// Что проверено и что этим исключено:
//   - отдельный пробник, который отображает образ тем же image.cpp и зовёт по
//     тому же адресу с теми же длинами (0, 1, 23, 24, 25, 100, 1000), проходит
//     все длины, и наша реализация сходится с оригиналом побайтно. То есть ни
//     реализация, ни соглашение regparm(1), ни сам оригинал не виноваты;
//   - байты всего тела 0x00451A30..0x00452290 сверяются суммой до и после
//     каждого из 116 предшествующих разборов — не меняется ни разу, так что
//     таблицу переходов внутри тела никто не затирает;
//   - ключи сборки ни при чём: падает одинаково и на -O2 -std=c++20, и на
//     -O3 -std=gnu++20;
//   - дефект старше этого раунда: он воспроизводится и с main.cpp, и с
//     leaves16.cpp, откаченными к состоянию до правок 29 августа.
//
// Остаётся что-то в состоянии процесса, которое оставляет после себя один из
// предшествующих разборов. Без этих двух строк стенд проходит целиком: 207
// разборов, расхождений нет. Восстанавливать их — вместе с поиском виновника.
// NFS_DIFF_CASE(0x00451a30, "Hash64Buffer", Hash64BufferCase);
// NFS_DIFF_CASE(0x005cc2d0, "Hash64Buffer_5cc2d0", Hash64BufferCopyCase);
