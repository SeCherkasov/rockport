#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom13.cpp — семи подмен тринадцатой полосы:
// зажим четвёрки в единичный отрезок, точка внутри треугольника в плоскости
// первой и третьей составляющих, защёлка направления стика, определитель
// матрицы четыре на четыре, подтяжка концов кубической под предел, коробка
// вокруг трёх точек и распаковка девяти коротких слов в строки матрицы.
//
// Наружу полоса не зовёт вовсе — ни одного `call` на семь тел, — и потому
// годится стенду целиком. Из образа она берёт восемь вещественных констант
// (ноль по 0x00890968 и единицу по 0x0089096C, множители по 0x00891048,
// 0x00894594, 0x00894210 и 0x008AE864, шаг тика по 0x00890984 и порог
// удержания по 0x008959E4) и три глобали защёлки.
//
// Три тела берут величину по модулю так, как это делает оригинал: сравнение
// с нулём и смена знака на одной из ветвей. Это не модуль — не-число остаётся
// собой, и минус ноль тоже, — поэтому набор входов у них обязан нести оба.
//
// Особого разбора требуют две вещи.
//
// Первая — `MatrixDeterminant` (0x004939D0). Она кончается на `fsubp st(3),st`
// и двух `fstp st(0)`, то есть последняя арифметическая операция и есть
// ответ, и лежит он в st(0) во всю ширину сопроцессора. Объявленная `float`,
// наша подмена просит GCC поставить перед возвратом `fstps`/`flds` и отдать
// число, которого оригинал не производил. Сверяется она во всю ширину
// регистра — иначе сужение обеих сторон округлит нашу ровно так же, как её
// округлил GCC, и они сойдутся.
//
// Не-числа в матрицу кладутся по одному: шестнадцать её ячеек сходятся в
// одно выражение, и на двух не-числах ответ выбирает уже x87 по величине
// мантиссы, а не наша арифметика. Та же причина, по которой заведён
// kQuietValues.
//
// Вторая — `LatchStickDirection` (0x007011E0). У неё есть память: три
// глобали по 0x00993EFC, которые она и читает, и пишет, и счётчик тика по
// 0x00925AE8. Обе стороны ходят в одни и те же адреса, поэтому состояние
// ставится заново перед каждым вызовом, а сравниваются и ответ, и то, что
// осталось в глобалях.

namespace nfs::math {

void ClampFourToUnit(void* vector);
bool PointInsideTriangleXZ(const void* point, const void* triangle);
int NFS_THISCALL LatchStickDirection(void* self, unsigned char immediate);
long double NFS_REGPARM3 MatrixDeterminant(const void* matrix);
void NFS_THISCALL ClampCurveEnds(void* self, float limit);
void* NFS_THISCALL BoundThreePointsXZ(void* result, const void* first,
                                      const void* second, const void* third);
void* NFS_THISCALL UnpackShortRowsToMatrix(const void* self, void* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareInt;
using ::nfs::diff::CompareWords;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

// 0x140 берётся защёлкой: она читает оси по 0x124 и 0x12C.
Twin<0x140> g_self;
Twin<0x80> g_a;
Twin<0x80> g_b;
Twin<0x80> g_c;
Twin<0x80> g_out;

void ResetAll() {
    g_self.Fill(0xcd);
    g_a.Fill(0xa5);
    g_b.Fill(0x5a);
    g_c.Fill(0x93);
    g_out.Fill(0x3c);
}

// Ответ снимается во всю ширину регистра, а не в ширину типа: у оригинала в
// st(0) остаётся то, что оставила последняя арифметическая операция.
// Значащих байт у `long double` на i386 десять, остальные два — набивка.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return CompareWords(label, &ours, &theirs, 10);
}

// Неудобные числа: на точных двоичных значениях округление посреди выражения
// не слышно по построению, и половина находок стенда приходит отсюда.
const float kPlain[] = {0.0f,  1.0f,   -1.0f, 0.5f,  -0.25f, 3.0f,
                        -7.5f, 100.0f, 1e-8f, 1e8f,  0.1f,   -0.3f,
                        0.35f, 0.7f,   0.75f, -2.5f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// ---------------------------------------------------------- 0x006C7340

int ClampFourToUnitCase() {
    using Fn = void(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c7340u);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kValueCount; ++base) {
        for (unsigned step = 1; step < 5; ++step) {
            ResetAll();
            for (unsigned f = 0; f < 4; ++f) {
                g_self.Seed(f * 4, kValues[(base + f * step) % kValueCount]);
            }
            nfs::math::ClampFourToUnit(g_self.Ours());
            original(g_self.Theirs());

            char name[64];
            snprintf(name, sizeof name, "ClampFourToUnit[%u]", label++);
            bad += g_self.Compare(name);
        }
    }

    // И на неудобных числах: верхний конец здесь выбор, а нижний — сравнение
    // с записью, и порог у них общий.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        ResetAll();
        for (unsigned f = 0; f < 4; ++f) {
            g_self.Seed(f * 4, kPlain[(base + f) % kPlainCount]);
        }
        nfs::math::ClampFourToUnit(g_self.Ours());
        original(g_self.Theirs());

        char name[64];
        snprintf(name, sizeof name, "ClampFourToUnit[%u]", label++);
        bad += g_self.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00762D00

int PointInsideTriangleXZCase() {
    using Fn = bool(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00762d00u);

    int bad = 0;
    unsigned label = 0;

    // Треугольник с настоящей площадью и точка, которая ходит по решётке
    // вокруг него: без этого знак первого ребра не меняется, вторая цепочка
    // не выбирается ни разу и половина тела остаётся непроверенной.
    const float corners[2][6] = {{0.0f, 0.0f, 4.0f, 0.0f, 0.0f, 4.0f},
                                 {0.0f, 0.0f, 0.0f, 4.0f, 4.0f, 0.0f}};
    for (unsigned winding = 0; winding < 2; ++winding) {
        for (unsigned along = 0; along < 7; ++along) {
            for (unsigned through = 0; through < 7; ++through) {
                ResetAll();
                for (unsigned v = 0; v < 3; ++v) {
                    g_a.Seed(v * 0x10 + 0x00, corners[winding][v * 2]);
                    g_a.Seed(v * 0x10 + 0x08, corners[winding][v * 2 + 1]);
                }
                g_self.Seed(0x00, static_cast<float>(along) * 0.9f - 1.0f);
                g_self.Seed(0x08, static_cast<float>(through) * 0.9f - 1.0f);

                const bool ours =
                    nfs::math::PointInsideTriangleXZ(g_self.Ours(), g_a.Ours());
                const bool theirs = original(g_self.Theirs(), g_a.Theirs());

                char name[72];
                snprintf(name, sizeof name, "PointInsideTriangleXZ.grid");
                bad += CompareInt(name, label++, ours ? 1 : 0, theirs ? 1 : 0);
                bad += g_self.Compare(name);
                bad += g_a.Compare(name);
            }
        }
    }

    // Особые значения — по обеим сторонам первой развилки: она решает, какая
    // из двух цепочек пойдёт в дело, и не-число уводит её на вторую.
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        g_self.Seed(0x00, kQuietValues[base]);
        g_self.Seed(0x08, kQuietValues[(base + 3) % kQuietValueCount]);
        for (unsigned v = 0; v < 3; ++v) {
            g_a.Seed(v * 0x10 + 0x00,
                     kQuietValues[(base + 1 + v * 2) % kQuietValueCount]);
            g_a.Seed(v * 0x10 + 0x08,
                     kQuietValues[(base + 2 + v * 4) % kQuietValueCount]);
        }
        const bool ours =
            nfs::math::PointInsideTriangleXZ(g_self.Ours(), g_a.Ours());
        const bool theirs = original(g_self.Theirs(), g_a.Theirs());

        bad += CompareInt("PointInsideTriangleXZ.special", label++,
                          ours ? 1 : 0, theirs ? 1 : 0);
    }
    return bad;
}

// ---------------------------------------------------------- 0x007011E0

// Три слова, которые защёлка и читает, и пишет; лежат подряд, снимаются и
// ставятся одним куском.
struct LatchState {
    int code;         // 0x00993EFC
    unsigned since;   // 0x00993F00
    unsigned flags;   // 0x00993F04
};

LatchState ReadLatch() {
    LatchState out;
    memcpy(&out, reinterpret_cast<const void*>(0x00993efcu), sizeof out);
    return out;
}

void WriteLatch(const LatchState& state) {
    memcpy(reinterpret_cast<void*>(0x00993efcu), &state, sizeof state);
}

int LatchStickDirectionCase() {
    using Fn = int NFS_THISCALL(void*, unsigned char);
    Fn* const original = nfs::OriginalAt<Fn>(0x007011e0u);

    if (!MakeWritable(0x00993efcu, 0x10) || !MakeWritable(0x00925ae8u, 4)) {
        printf("    LatchStickDirection: глобали не открылись на запись\n");
        return 1;
    }

    int bad = 0;
    unsigned label = 0;
    const unsigned ticks[] = {0u, 1u, 100u, 1000u, 0x7fffffffu, 0xffffffffu};
    const int codes[] = {0, 1, 2, 4, 8};
    const unsigned tickCount = sizeof ticks / sizeof ticks[0];
    const unsigned codeCount = sizeof codes / sizeof codes[0];

    for (unsigned base = 0; base < kValueCount; ++base) {
        for (unsigned t = 0; t < tickCount; ++t) {
            for (unsigned c = 0; c < codeCount; ++c) {
                for (unsigned started = 0; started < 2; ++started) {
                    for (unsigned immediate = 0; immediate < 2; ++immediate) {
                        ResetAll();
                        g_self.Seed(0x124, kValues[base]);
                        g_self.Seed(0x12c, kValues[(base + 5) % kValueCount]);

                        LatchState seed;
                        seed.code = codes[c];
                        seed.since = ticks[t] / 2u;
                        seed.flags = started ? 1u : 0u;

                        *reinterpret_cast<unsigned*>(0x00925ae8u) = ticks[t];
                        WriteLatch(seed);
                        const int ours = nfs::math::LatchStickDirection(
                            g_self.Ours(),
                            static_cast<unsigned char>(immediate));
                        const LatchState afterOurs = ReadLatch();

                        *reinterpret_cast<unsigned*>(0x00925ae8u) = ticks[t];
                        WriteLatch(seed);
                        const int theirs =
                            original(g_self.Theirs(),
                                     static_cast<unsigned char>(immediate));
                        const LatchState afterTheirs = ReadLatch();

                        bad += CompareInt("LatchStickDirection", label, ours,
                                          theirs);
                        char name[72];
                        snprintf(name, sizeof name,
                                 "LatchStickDirection.globals[%u]", label++);
                        bad += CompareWords(name, &afterOurs, &afterTheirs,
                                            sizeof afterOurs);
                        bad += g_self.Compare(name);
                    }
                }
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x004939D0

int MatrixDeterminantCase() {
    using WideFn = long double NFS_REGPARM3(const void*);
    WideFn* const original = nfs::OriginalAt<WideFn>(0x004939d0u);

    WideFn* const ours = &nfs::math::MatrixDeterminant;

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned step = 1; step < 6; ++step) {
            ResetAll();
            for (unsigned f = 0; f < 16; ++f) {
                g_self.Seed(f * 4, kPlain[(base + f * step) % kPlainCount]);
            }
            const long double mine = ours(g_self.Ours());
            const long double theirs = original(g_self.Theirs());

            bad += CompareWide("MatrixDeterminant", label++, mine, theirs);
            bad += g_self.Compare("MatrixDeterminant");
        }
    }

    // Особое значение — по одному на матрицу: два не-числа в одном выражении
    // разбирает уже x87, а не наша арифметика.
    for (unsigned cell = 0; cell < 16; ++cell) {
        for (unsigned v = 0; v < kQuietValueCount; ++v) {
            ResetAll();
            for (unsigned f = 0; f < 16; ++f) {
                g_self.Seed(f * 4, kPlain[(f * 3 + 1) % kPlainCount]);
            }
            g_self.Seed(cell * 4, kQuietValues[v]);

            const long double mine = ours(g_self.Ours());
            const long double theirs = original(g_self.Theirs());

            bad += CompareWide("MatrixDeterminant.special", label++, mine,
                               theirs);
            bad += g_self.Compare("MatrixDeterminant.special");
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0046BCE0

int ClampCurveEndsCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046bce0u);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned limitIndex = 0; limitIndex < kPlainCount; ++limitIndex) {
            ResetAll();
            g_self.Seed(0x10, kPlain[base]);
            g_self.Seed(0x14, kPlain[(base + 5) % kPlainCount]);
            g_self.Seed(0x24, kPlain[(base + 9) % kPlainCount]);

            nfs::math::ClampCurveEnds(g_self.Ours(), kPlain[limitIndex]);
            original(g_self.Theirs(), kPlain[limitIndex]);

            char name[64];
            snprintf(name, sizeof name, "ClampCurveEnds[%u]", label++);
            bad += g_self.Compare(name);
        }
    }

    // Особые значения: пролёт нулевой даёт бесконечность в обратном, а
    // умножение на ноль превращает её в не-число — оригинал это делает.
    for (unsigned base = 0; base < kValueCount; ++base) {
        for (unsigned limitIndex = 0; limitIndex < kValueCount; ++limitIndex) {
            ResetAll();
            g_self.Seed(0x10, kValues[base]);
            g_self.Seed(0x14, kValues[(base + 3) % kValueCount]);
            g_self.Seed(0x24, kValues[(base + 7) % kValueCount]);

            nfs::math::ClampCurveEnds(g_self.Ours(), kValues[limitIndex]);
            original(g_self.Theirs(), kValues[limitIndex]);

            char name[64];
            snprintf(name, sizeof name, "ClampCurveEnds.special[%u]", label++);
            bad += g_self.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x007641F0

int BoundThreePointsXZCase() {
    using Fn = void* NFS_THISCALL(void*, const void*, const void*,
                                  const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007641f0u);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kValueCount; ++base) {
        for (unsigned step = 1; step < 5; ++step) {
            ResetAll();
            g_a.Seed(0x00, kValues[base]);
            g_a.Seed(0x08, kValues[(base + step) % kValueCount]);
            g_b.Seed(0x00, kValues[(base + step * 2) % kValueCount]);
            g_b.Seed(0x08, kValues[(base + step * 3) % kValueCount]);
            g_c.Seed(0x00, kValues[(base + step * 4) % kValueCount]);
            g_c.Seed(0x08, kValues[(base + step * 5) % kValueCount]);

            void* const mine = nfs::math::BoundThreePointsXZ(
                g_out.Ours(), g_a.Ours(), g_b.Ours(), g_c.Ours());
            void* const theirs = original(g_out.Theirs(), g_a.Theirs(),
                                          g_b.Theirs(), g_c.Theirs());

            char name[64];
            snprintf(name, sizeof name, "BoundThreePointsXZ[%u]", label);
            bad += CompareInt(name, label++, mine == g_out.Ours() ? 1 : 0,
                              theirs == g_out.Theirs() ? 1 : 0);
            bad += g_out.Compare(name);
            bad += g_a.Compare(name);
            bad += g_b.Compare(name);
            bad += g_c.Compare(name);
        }
    }

    // Приёмник поверх первого источника. Оригинал начинает каждое из четырёх
    // значений с третьей точки и первую читает последней, а пишет по ходу —
    // так что частичное наложение здесь и есть настоящий вопрос.
    for (unsigned base = 0; base < kValueCount; ++base) {
        for (unsigned shift = 0; shift < 3; ++shift) {
            ResetAll();
            for (unsigned v = 0; v < 3; ++v) {
                g_a.Seed(v * 0x10 + 0x00,
                         kValues[(base + v * 2) % kValueCount]);
                g_a.Seed(v * 0x10 + 0x08,
                         kValues[(base + v * 3 + 1) % kValueCount]);
            }
            char* const oursBase = static_cast<char*>(g_a.Ours());
            char* const theirsBase = static_cast<char*>(g_a.Theirs());
            const unsigned to = shift * 4;
            nfs::math::BoundThreePointsXZ(oursBase + to, oursBase,
                                          oursBase + 0x10, oursBase + 0x20);
            original(theirsBase + to, theirsBase, theirsBase + 0x10,
                     theirsBase + 0x20);

            char name[64];
            snprintf(name, sizeof name, "BoundThreePointsXZ.alias[%u]",
                     label++);
            bad += g_a.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006BEEB0

int UnpackShortRowsToMatrixCase() {
    using Fn = void* NFS_THISCALL(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006beeb0u);

    const short packed[] = {0,      1,     -1,     0x7fff, -0x8000,
                            0x100,  -0x100, 0x2000, 3,      -7,
                            0x0555, -0x333};
    const unsigned packedCount = sizeof packed / sizeof packed[0];

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < packedCount; ++base) {
        for (unsigned step = 1; step < 5; ++step) {
            ResetAll();
            for (unsigned w = 0; w < 9; ++w) {
                g_self.SeedShort(0x2c + w * 2,
                                 packed[(base + w * step) % packedCount]);
            }
            void* const mine =
                nfs::math::UnpackShortRowsToMatrix(g_self.Ours(), g_out.Ours());
            void* const theirs = original(g_self.Theirs(), g_out.Theirs());

            char name[72];
            snprintf(name, sizeof name, "UnpackShortRowsToMatrix[%u]", label);
            bad += CompareInt(name, label++, mine == g_out.Ours() ? 1 : 0,
                              theirs == g_out.Theirs() ? 1 : 0);
            bad += g_out.Compare(name);
            bad += g_self.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006c7340, "ClampFourToUnit", ClampFourToUnitCase);
NFS_DIFF_CASE(0x00762d00, "PointInsideTriangleXZ", PointInsideTriangleXZCase);
NFS_DIFF_CASE(0x007011e0, "LatchStickDirection", LatchStickDirectionCase);
NFS_DIFF_CASE(0x004939d0, "MatrixDeterminant", MatrixDeterminantCase);
NFS_DIFF_CASE(0x0046bce0, "ClampCurveEnds", ClampCurveEndsCase);
NFS_DIFF_CASE(0x007641f0, "BoundThreePointsXZ", BoundThreePointsXZCase);
NFS_DIFF_CASE(0x006beeb0, "UnpackShortRowsToMatrix",
              UnpackShortRowsToMatrixCase);
