#include <stdio.h>
#include <string.h>

#include <initializer_list>

#include "case.h"
#include "core/original.h"

// Разборы для четвёртой партии MMX-ядер: video/bandfiltermodesmmx.cpp
// (0x00808F3E -- MMX-форма фильтра полос низкого режима, 0x0080A1E5 --
// высокого). Сверяется вся рабочая область целиком: оба кадра, таблица
// квантователей, суммы дисперсий, таблица порогов и запись контекста.
//
// Входы: гладкий наклон (фильтр срабатывает), наклон с мелким шумом,
// шум во всю ширину, полосы из 0 и 255 (насыщение `packuswb`) и почти
// ровное поле со ступенькой на границе блока (срабатывает поправка
// краевых строк). Пороги: 0..3 (блок не фильтруется), средние, крупные,
// 0x1234 (перенос в 16-битном произведении предела), -1 и 0x10005
// (в слова идёт только младшая половина). Шаг строки +64 и -64; кадры
// раздельные и один и тот же (второй проход идёт по уже записанному).
// Число блоков 1..6, первый блок 0 и 2. Ноль блоков с первым нулевым
// стенд не даёт: второй проход у оригинала идёт тогда до first + count - 1
// = 0xFFFFFFFF, то есть по всей памяти (и у нашей стороны так же).
//
// MMX-ядра выходят без `emms`; после каждого вызова стенд делает его сам.
// 0x0080A1E5 читает ещё таблицу пределов поправки по указателю в
// 0x009C67EC и её номер в +0x0C контекста: стенд ставит указатель на
// таблицу своей копии перед каждым вызовом и возвращает прежний в конце.
// Пределы: 0, 3, 8, 0x7FFF, 0x8000, -1 и 0x12345 (младшая половина).
//
// Файл кладётся в tests/diff/, исходник -- в DIFF_OURS.

namespace nfs::video {
void FilterBand_808f3e(void*, const unsigned char*, unsigned char*, int,
                       unsigned, unsigned, const int*);
void FilterBand_80a1e5(void*, const unsigned char*, unsigned char*, int,
                       unsigned, unsigned, const int*);
}  // namespace nfs::video

namespace {

namespace v = ::nfs::video;

using BandFn = void(void*, const unsigned char*, unsigned char*, int,
                    unsigned, unsigned, const int*);

const int kPitch = 64;
const int kRows = 26;
const unsigned kArena = 0x2000;
const unsigned kSource = 0x0000;   // 26 строк по kPitch
const unsigned kTarget = 0x0800;   // 26 строк по kPitch
const unsigned kQuant = 0x1000;    // 32 слова
const unsigned kSums = 0x1100;     // 32 слова
const unsigned kLimits = 0x1200;   // 16 слов порогов
const unsigned kContext = 0x1300;  // запись контекста, 0x40 байт
const unsigned kCorrect = 0x1400;  // 8 слов пределов поправки

// Указатель на таблицу пределов поправки, которую читает 0x0080A1E5.
const unsigned kCorrectTable = 0x009c67ecu;

unsigned g_seed = 1;
unsigned Next() {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

// Узор кадра: 0 -- гладкий наклон, 1 -- наклон с шумом +-2, 2 -- шум,
// 3 -- полосы из 0 и 255, 4 -- ровное поле со ступенькой через 8.
unsigned char Pixel(int pattern, int x, int y) {
    switch (pattern) {
    case 0:
        return static_cast<unsigned char>(40 + x * 2 + y * 3);
    case 1:
        return static_cast<unsigned char>(90 + x + y +
                                          static_cast<int>(Next() % 5) - 2);
    case 2:
        return static_cast<unsigned char>(Next());
    case 3:
        return ((x / 3 + y / 2) & 1) ? 0xff : 0x00;
    default:
        return static_cast<unsigned char>(
            100 + ((x >> 3) & 1) * 9 + ((y >> 3) & 1) * 5 +
            static_cast<int>(Next() % 3));
    }
}

void Fill(unsigned char* arena, int pattern, int thresholds,
          int correct) {
    memset(arena, 0x5a, kArena);
    for (int y = 0; y < kRows; ++y) {
        for (int x = 0; x < kPitch; ++x) {
            arena[kSource + y * kPitch + x] = Pixel(pattern, x, y);
            arena[kTarget + y * kPitch + x] = Pixel(pattern, x + 5, y + 1);
        }
    }
    int* const quant = reinterpret_cast<int*>(arena + kQuant);
    int* const sums = reinterpret_cast<int*>(arena + kSums);
    for (int i = 0; i < 32; ++i) {
        quant[i] = static_cast<int>(Next() % 16);
        sums[i] = static_cast<int>(Next() % 1000);
    }
    static const int kSets[4][16] = {
        {0, 1, 2, 3, 4, 5, 8, 12, 16, 24, 32, 48, 64, 96, 127, 200},
        {3, 4, 3, 40, 3, 60, 3, 80, 3, 100, 3, 0x1234, 3, 250, 3, 7},
        {-1, 0x10005, 0x7fff, 0x8000, 5, 9, 17, 33, 65, 129, 255, 256,
         1000, 4, 3, 0},
        {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6},
    };
    int* const limits = reinterpret_cast<int*>(arena + kLimits);
    for (int i = 0; i < 16; ++i) {
        limits[i] = kSets[thresholds][i];
    }
    // Пределы поправки: 0, мелкие, крупные, края слова (в слова идёт
    // только младшая половина).
    static const int kCorrections[8] = {0,      1,      3,  8,
                                        0x7fff, 0x8000, -1, 0x12345};
    int* const corrections = reinterpret_cast<int*>(arena + kCorrect);
    for (int i = 0; i < 8; ++i) {
        corrections[i] = kCorrections[i];
    }
    unsigned char* const context = arena + kContext;
    *reinterpret_cast<int*>(context + 0x0c) = correct;
    *reinterpret_cast<unsigned char**>(context + 0x24) = arena + kQuant;
    *reinterpret_cast<unsigned char**>(context + 0x28) = arena + kSums;
}

struct Shape {
    int stride;
    bool same;
    unsigned count;
    unsigned first;
};

void Call(BandFn* fn, unsigned char* arena, const Shape& s) {
    *reinterpret_cast<unsigned char**>(kCorrectTable) = arena + kCorrect;
    const int middle = kPitch * 12 + 8;
    unsigned char* const source =
        arena + (s.same ? kTarget : kSource) + middle;
    unsigned char* const target = arena + kTarget + middle;
    fn(arena + kContext, source, target, s.stride, s.count, s.first,
       reinterpret_cast<const int*>(arena + kLimits));
}

int Run(const char* name, unsigned address, BandFn* ours, int pattern,
        int thresholds, int correct, const Shape& s) {
    alignas(16) static unsigned char mine[kArena];
    alignas(16) static unsigned char theirs[kArena];
    const unsigned seed = g_seed;
    Fill(mine, pattern, thresholds, correct);
    g_seed = seed;
    Fill(theirs, pattern, thresholds, correct);
    // Указатели в контексте -- свои у каждой копии.
    Call(ours, mine, s);
    __asm__ volatile("emms");
    Call(::nfs::OriginalAt<BandFn>(address), theirs, s);
    __asm__ volatile("emms");
    // Указатели контекста различаются по построению: сравнить без них.
    memset(mine + kContext, 0, 0x40);
    memset(theirs + kContext, 0, 0x40);
    char what[160];
    snprintf(what, sizeof(what),
             "%s[узор %d, пороги %d, поправка %d, шаг %d, %s, блоков %u с "
             "%u]",
             name, pattern, thresholds, correct, s.stride,
             s.same ? "на месте" : "в другой", s.count, s.first);
    return ::nfs::diff::CompareWords(what, mine, theirs, kArena);
}

int RunBand(const char* name, unsigned address, BandFn* ours,
            std::initializer_list<int> corrections) {
    const unsigned char* const saved =
        *reinterpret_cast<unsigned char**>(kCorrectTable);
    int bad = 0;
    int cases = 0;
    for (int correct : corrections)
    for (int pattern = 0; pattern < 5; ++pattern) {
        for (int thresholds = 0; thresholds < 4; ++thresholds) {
            for (int stride : {kPitch, -kPitch}) {
                for (bool same : {false, true}) {
                    for (unsigned count : {1u, 2u, 3u, 6u}) {
                        for (unsigned first : {0u, 2u}) {
                            const Shape s = {stride, same, count, first};
                            bad += Run(name, address, ours, pattern,
                                       thresholds, correct, s);
                            ++cases;
                        }
                    }
                }
            }
        }
    }
    *reinterpret_cast<const unsigned char**>(kCorrectTable) = saved;
    printf("    %s: разборов: %d\n", name, cases);
    return bad;
}

int LowCase() {
    return RunBand("FilterBand_808f3e", 0x00808f3eu, v::FilterBand_808f3e,
                   {0});
}

int HighCase() {
    return RunBand("FilterBand_80a1e5", 0x0080a1e5u, v::FilterBand_80a1e5,
                   {0, 2, 3, 4, 5, 6, 7});
}

}  // namespace

NFS_DIFF_CASE(0x00808f3e, "BandFilterMmxLow", LowCase);
NFS_DIFF_CASE(0x0080a1e5, "BandFilterMmxHigh", HighCase);
