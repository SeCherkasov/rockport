#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom19.cpp — пяти подмен девятнадцатой полосы:
// четвёрка через матрицу четыре на четыре, распаковка упакованного цвета с
// тремя необязательными поправками, два прогона точек через аффинное
// преобразование (со своим шагом и без) и произведение трёх на три.
//
// Наружу полоса не зовёт вовсе — ни одного `call` на пять тел, — и годится
// стенду целиком. Из образа она берёт два числа: множитель одной двести
// пятьдесят пятой по 0x00899DD0 и два в тридцать второй по 0x00891214.
//
// Три вещи здесь надо проверить нарочно, и ни одна из них не видна ни одной
// механической проверке.
//
// Первое — **наложение**. Три тела из пяти спрашивают, не совпадает ли
// источник с приёмником, и у трёх ответ на этом не кончается: у оригинала
// половины не просто ходят разными путями, а складывают три произведения в
// разном порядке. Порядок сложения — часть ответа, поэтому обе половины
// проверяются порознь, и наложение здесь не «ещё один вход», а половина
// разбора.
//
// Второе — **частичное** наложение. У произведения трёх на три приёмником
// может быть любой из двух источников, оба сразу, и ни один. Четыре случая
// разбираются все четыре: оригинал снимает копию только тогда, когда она
// нужна, и «оба сразу» у него отдельная ветвь — копия делается одна.
//
// Третье — **округление у распаковки цвета**. Первый канал оригинал держит на
// стеке сопроцессора во всю ширину до самой первой поправки, а три остальных
// округляет по дороге. Асимметрия эта его, и проверить её можно только
// неудобными числами: на долях, у которых двоичного представления нет,
// широкая сумма и узкая расходятся младшим битом.
//
// Шагом прогона нуль значит двенадцать — это в самом оригинале, а не
// послабление разбора, — и оба шага проверяются: и нулевой, и заданный, и
// заданный больше точки.

namespace nfs::math {

void MultiplyFourByMatrix(const void* source, const void* matrix,
                          void* destination);
void UnpackColourWithOffsets(unsigned packed, const void* shift,
                             const void* scale, const void* secondShift,
                             void* result);
void NFS_THISCALL CarryPointsThroughAffine(const void* self, unsigned count,
                                           void* source, void* destination);
void NFS_THISCALL CarryStridedPointsThroughAffine(const void* self,
                                                  unsigned count, void* source,
                                                  unsigned sourceStride,
                                                  void* destination,
                                                  unsigned destinationStride);
void MultiplyThreeByThree(const void* first, const void* second, void* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::Twin;

// Матрица четыре на четыре, аффинное преобразование объекта и три на три —
// самое большое здесь шестьдесят четыре байта; сверх того берётся запас, куда
// подмена писать не должна.
Twin<0x80> g_self;
Twin<0x80> g_source;
Twin<0x80> g_target;
Twin<0x40> g_shift;
Twin<0x40> g_scale;
Twin<0x40> g_second;

void ResetAll() {
    g_self.Fill(0xcd);
    g_source.Fill(0xa5);
    g_target.Fill(0x3c);
    g_shift.Fill(0x5a);
    g_scale.Fill(0x93);
    g_second.Fill(0x6e);
}

// Неудобные числа: на точных двоичных значениях округление посреди выражения
// не слышно по построению.
const float kPlain[] = {0.1f,   -0.3f,  0.35f, 0.7f,   0.75f, -2.5f,
                        1.0f,   -1.0f,  0.5f,  -0.25f, 3.0f,  -7.5f,
                        100.0f, 1e-8f,  1e8f,  0.0f,   1e-30f, 0.9f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// Залить блок решёткой неудобных чисел с заданного сдвига.
void SeedGrid(Twin<0x80>& block, unsigned base, unsigned words,
              unsigned step = 1) {
    for (unsigned word = 0; word < words; ++word) {
        block.Seed(word * 4, kPlain[(base + word * step) % kPlainCount]);
    }
}

// ---------------------------------------------------------- 0x005C5EE0

int MultiplyFourByMatrixCase() {
    using Fn = void(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c5ee0u);

    int bad = 0;
    unsigned label = 0;
    char name[72];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        // Раздельные источник и приёмник.
        ResetAll();
        SeedGrid(g_source, base, 4);
        SeedGrid(g_self, base + 3, 16, 3);
        nfs::math::MultiplyFourByMatrix(g_source.Ours(), g_self.Ours(),
                                        g_target.Ours());
        original(g_source.Theirs(), g_self.Theirs(), g_target.Theirs());
        snprintf(name, sizeof name, "MultiplyFourByMatrix.apart[%u]", label);
        bad += g_target.Compare(name);
        bad += g_source.Compare(name);
        bad += g_self.Compare(name);

        // Источник и есть приёмник: оригинал уводит четыре суммы на стек.
        ResetAll();
        SeedGrid(g_source, base, 4);
        SeedGrid(g_self, base + 3, 16, 3);
        nfs::math::MultiplyFourByMatrix(g_source.Ours(), g_self.Ours(),
                                        g_source.Ours());
        original(g_source.Theirs(), g_self.Theirs(), g_source.Theirs());
        snprintf(name, sizeof name, "MultiplyFourByMatrix.alias[%u]", label);
        bad += g_source.Compare(name);
        bad += g_self.Compare(name);

        // Приёмник, сдвинутый внутрь источника на слово: у тела, которое
        // держит все чтения выше первой записи, это законно, а у того, что
        // публикует по дороге, — уже нет.
        ResetAll();
        SeedGrid(g_source, base, 8);
        SeedGrid(g_self, base + 3, 16, 3);
        nfs::math::MultiplyFourByMatrix(g_source.Ours(), g_self.Ours(),
                                        static_cast<char*>(g_source.Ours()) + 4);
        original(g_source.Theirs(), g_self.Theirs(),
                 static_cast<char*>(g_source.Theirs()) + 4);
        snprintf(name, sizeof name, "MultiplyFourByMatrix.shifted[%u]", label);
        bad += g_source.Compare(name);
        ++label;
    }

    // Особые значения — по одному не-числу на прогон: шестнадцать ячеек
    // матрицы сходятся в одно выражение, и на двух не-числах ответ выбирает
    // x87 по величине мантиссы, а не наша арифметика.
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        for (unsigned word = 0; word < 4; ++word) {
            g_source.Seed(word * 4, kPlain[(base + word) % kPlainCount]);
        }
        for (unsigned word = 0; word < 16; ++word) {
            g_self.Seed(word * 4, kPlain[(base + word * 3) % kPlainCount]);
        }
        g_source.Seed((base % 4) * 4, kQuietValues[base]);

        nfs::math::MultiplyFourByMatrix(g_source.Ours(), g_self.Ours(),
                                        g_target.Ours());
        original(g_source.Theirs(), g_self.Theirs(), g_target.Theirs());
        snprintf(name, sizeof name, "MultiplyFourByMatrix.special[%u]", label++);
        bad += g_target.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C83D0

int UnpackColourWithOffsetsCase() {
    using Fn = void(unsigned, const void*, const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c83d0u);

    const unsigned kPacked[] = {0x00000000u, 0xffffffffu, 0x80402010u,
                                0x01020304u, 0x7f7f7f7fu, 0xfe01fe01u,
                                0x12345678u, 0xabcdef00u};
    const unsigned kPackedCount = sizeof(kPacked) / sizeof(kPacked[0]);

    int bad = 0;
    unsigned label = 0;
    char name[72];

    for (unsigned which = 0; which < kPackedCount; ++which) {
        // Все восемь сочетаний «есть поправка / нет поправки»: каждая из трёх
        // проверяется на ноль по отдельности, и пропущенная оставляет канал
        // тем, чем он был.
        for (unsigned mask = 0; mask < 8; ++mask) {
            ResetAll();
            SeedGrid(g_source, which, 4);  // не нужен, но пусть будет залит
            for (unsigned word = 0; word < 4; ++word) {
                g_shift.Seed(word * 4, kPlain[(which + word) % kPlainCount]);
                g_scale.Seed(word * 4, kPlain[(which + word + 5) % kPlainCount]);
                g_second.Seed(word * 4,
                              kPlain[(which + word + 9) % kPlainCount]);
            }

            const void* const shiftOurs =
                (mask & 1) != 0 ? g_shift.Ours() : nullptr;
            const void* const shiftTheirs =
                (mask & 1) != 0 ? g_shift.Theirs() : nullptr;
            const void* const scaleOurs =
                (mask & 2) != 0 ? g_scale.Ours() : nullptr;
            const void* const scaleTheirs =
                (mask & 2) != 0 ? g_scale.Theirs() : nullptr;
            const void* const secondOurs =
                (mask & 4) != 0 ? g_second.Ours() : nullptr;
            const void* const secondTheirs =
                (mask & 4) != 0 ? g_second.Theirs() : nullptr;

            nfs::math::UnpackColourWithOffsets(kPacked[which], shiftOurs,
                                               scaleOurs, secondOurs,
                                               g_target.Ours());
            original(kPacked[which], shiftTheirs, scaleTheirs, secondTheirs,
                     g_target.Theirs());

            snprintf(name, sizeof name, "UnpackColourWithOffsets[%u.%u]",
                     which, mask);
            bad += g_target.Compare(name);
            bad += g_shift.Compare(name);
            bad += g_scale.Compare(name);
            bad += g_second.Compare(name);
            ++label;
        }
    }
    (void)label;
    return bad;
}

// ---------------------------------------------------------- 0x00492EF0

int CarryPointsThroughAffineCase() {
    using Fn = void NFS_THISCALL(const void*, unsigned, void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00492ef0u);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned count = 0; count < 4; ++count) {
            // Раздельные буферы.
            ResetAll();
            SeedGrid(g_self, base, 16, 3);
            SeedGrid(g_source, base + 1, 12);
            nfs::math::CarryPointsThroughAffine(g_self.Ours(), count,
                                                g_source.Ours(),
                                                g_target.Ours());
            original(g_self.Theirs(), count, g_source.Theirs(),
                     g_target.Theirs());
            snprintf(name, sizeof name, "CarryPointsThroughAffine.apart[%u.%u]",
                     base, count);
            bad += g_target.Compare(name);
            bad += g_source.Compare(name);
            bad += g_self.Compare(name);

            // На месте: у оригинала это другая ветвь, и складывает она в
            // другом порядке.
            ResetAll();
            SeedGrid(g_self, base, 16, 3);
            SeedGrid(g_source, base + 1, 12);
            nfs::math::CarryPointsThroughAffine(g_self.Ours(), count,
                                                g_source.Ours(),
                                                g_source.Ours());
            original(g_self.Theirs(), count, g_source.Theirs(),
                     g_source.Theirs());
            snprintf(name, sizeof name, "CarryPointsThroughAffine.alias[%u.%u]",
                     base, count);
            bad += g_source.Compare(name);
            bad += g_self.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00492DC0

int CarryStridedPointsThroughAffineCase() {
    using Fn = void NFS_THISCALL(const void*, unsigned, void*, unsigned, void*,
                                 unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00492dc0u);

    const unsigned kStrides[] = {0u, 0x0cu, 0x10u};

    int bad = 0;
    char name[88];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned reading = 0; reading < 3; ++reading) {
            for (unsigned writing = 0; writing < 3; ++writing) {
                const unsigned count = 3;

                ResetAll();
                SeedGrid(g_self, base, 16, 3);
                SeedGrid(g_source, base + 1, 20);
                nfs::math::CarryStridedPointsThroughAffine(
                    g_self.Ours(), count, g_source.Ours(), kStrides[reading],
                    g_target.Ours(), kStrides[writing]);
                original(g_self.Theirs(), count, g_source.Theirs(),
                         kStrides[reading], g_target.Theirs(),
                         kStrides[writing]);
                snprintf(name, sizeof name,
                         "CarryStridedPoints.apart[%u.%u.%u]", base, reading,
                         writing);
                bad += g_target.Compare(name);
                bad += g_source.Compare(name);
                bad += g_self.Compare(name);

                // На месте сравниваются указатели, а не отрезки: разные шаги
                // при равных началах — это всё ещё ветвь «на месте».
                ResetAll();
                SeedGrid(g_self, base, 16, 3);
                SeedGrid(g_source, base + 1, 20);
                nfs::math::CarryStridedPointsThroughAffine(
                    g_self.Ours(), count, g_source.Ours(), kStrides[reading],
                    g_source.Ours(), kStrides[writing]);
                original(g_self.Theirs(), count, g_source.Theirs(),
                         kStrides[reading], g_source.Theirs(),
                         kStrides[writing]);
                snprintf(name, sizeof name,
                         "CarryStridedPoints.alias[%u.%u.%u]", base, reading,
                         writing);
                bad += g_source.Compare(name);
                bad += g_self.Compare(name);
            }
        }
    }

    // Пустой прогон: счётчик проверяется до первого чтения.
    ResetAll();
    SeedGrid(g_self, 0, 16, 3);
    SeedGrid(g_source, 1, 20);
    nfs::math::CarryStridedPointsThroughAffine(g_self.Ours(), 0,
                                               g_source.Ours(), 0,
                                               g_target.Ours(), 0);
    original(g_self.Theirs(), 0, g_source.Theirs(), 0, g_target.Theirs(), 0);
    bad += g_target.Compare("CarryStridedPoints.empty");
    bad += g_source.Compare("CarryStridedPoints.empty");
    return bad;
}

// ---------------------------------------------------------- 0x005C6D90

int MultiplyThreeByThreeCase() {
    using Fn = void(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c6d90u);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        // Все три раздельны.
        ResetAll();
        SeedGrid(g_self, base, 9);
        SeedGrid(g_source, base + 4, 9);
        nfs::math::MultiplyThreeByThree(g_self.Ours(), g_source.Ours(),
                                        g_target.Ours());
        original(g_self.Theirs(), g_source.Theirs(), g_target.Theirs());
        snprintf(name, sizeof name, "MultiplyThreeByThree.apart[%u]", base);
        bad += g_target.Compare(name);
        bad += g_self.Compare(name);
        bad += g_source.Compare(name);

        // Приёмник — первый источник.
        ResetAll();
        SeedGrid(g_self, base, 9);
        SeedGrid(g_source, base + 4, 9);
        nfs::math::MultiplyThreeByThree(g_self.Ours(), g_source.Ours(),
                                        g_self.Ours());
        original(g_self.Theirs(), g_source.Theirs(), g_self.Theirs());
        snprintf(name, sizeof name, "MultiplyThreeByThree.first[%u]", base);
        bad += g_self.Compare(name);
        bad += g_source.Compare(name);

        // Приёмник — второй источник.
        ResetAll();
        SeedGrid(g_self, base, 9);
        SeedGrid(g_source, base + 4, 9);
        nfs::math::MultiplyThreeByThree(g_self.Ours(), g_source.Ours(),
                                        g_source.Ours());
        original(g_self.Theirs(), g_source.Theirs(), g_source.Theirs());
        snprintf(name, sizeof name, "MultiplyThreeByThree.second[%u]", base);
        bad += g_self.Compare(name);
        bad += g_source.Compare(name);

        // Оба источника — одно и то же место, и оно же приёмник: копия у
        // оригинала делается одна.
        ResetAll();
        SeedGrid(g_self, base, 9);
        nfs::math::MultiplyThreeByThree(g_self.Ours(), g_self.Ours(),
                                        g_self.Ours());
        original(g_self.Theirs(), g_self.Theirs(), g_self.Theirs());
        snprintf(name, sizeof name, "MultiplyThreeByThree.both[%u]", base);
        bad += g_self.Compare(name);

        // Оба источника одно место, а приёмник другое: копий не нужно вовсе.
        ResetAll();
        SeedGrid(g_self, base, 9);
        nfs::math::MultiplyThreeByThree(g_self.Ours(), g_self.Ours(),
                                        g_target.Ours());
        original(g_self.Theirs(), g_self.Theirs(), g_target.Theirs());
        snprintf(name, sizeof name, "MultiplyThreeByThree.same[%u]", base);
        bad += g_target.Compare(name);
        bad += g_self.Compare(name);
    }

    // Особые значения — по одному на прогон.
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        SeedGrid(g_self, base, 9);
        SeedGrid(g_source, base + 4, 9);
        g_self.Seed((base % 9) * 4, kQuietValues[base]);

        nfs::math::MultiplyThreeByThree(g_self.Ours(), g_source.Ours(),
                                        g_target.Ours());
        original(g_self.Theirs(), g_source.Theirs(), g_target.Theirs());
        snprintf(name, sizeof name, "MultiplyThreeByThree.special[%u]", base);
        bad += g_target.Compare(name);
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x005c5ee0, "MultiplyFourByMatrix", MultiplyFourByMatrixCase);
NFS_DIFF_CASE(0x005c83d0, "UnpackColourWithOffsets",
              UnpackColourWithOffsetsCase);
NFS_DIFF_CASE(0x00492ef0, "CarryPointsThroughAffine",
              CarryPointsThroughAffineCase);
NFS_DIFF_CASE(0x00492dc0, "CarryStridedPointsThroughAffine",
              CarryStridedPointsThroughAffineCase);
NFS_DIFF_CASE(0x005c6d90, "MultiplyThreeByThree", MultiplyThreeByThreeCase);
