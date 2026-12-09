#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom10.cpp — восьми подмен десятой полосы:
// взвешенный центр детей, зажатая с обоих концов квадратичная, вход и выход
// луча из плиты, произведение кватернионов, выборка из ключевой таблицы,
// сравнение накопленного с потраченным, кривая отклика с осью и шестнадцать
// смещений выборки.
//
// Наружу полоса не зовёт вовсе — вся она арифметика над переданной памятью и
// пятью глобалями, — и потому целиком годится стенду. Спрашивает он то, чего
// не видит ни одна из двадцати одной механической проверки: маски `fnstsw`,
// округления посреди выражения и ширину ответа.
//
// Масок здесь семнадцать, и разбирается каждая по своему адресу:
//
//   * `test ah,0x41` с `jne` (0x00696ED8, 0x00651354, 0x0065136F, 0x006C94ED,
//     0x00653825, 0x0068E29E, 0x0068E2AD, 0x006C3466) — «несравнимы» уходит
//     вместе с «меньше» и «равно»: обычные `x > y` и `!(x > y)`;
//   * `test ah,0x41` с `jp` (0x006C948F, 0x006537A5, 0x006C344D) —
//     «несравнимы» уходит вместе с «больше»: это `!(x <= y)`, а не `x > y`;
//   * `test ah,0x1` с `jne` (0x006537BD, 0x006537DF) — «несравнимы» уходит
//     вместе с «меньше»: обычное `x >= y`;
//   * `test ah,0x5` с `jp` (0x0068E279, 0x006C347F, 0x006C34C7) — уходит
//     «больше», «равно» и «несравнимы» разом, остаётся строгое «меньше»:
//     обычное `x < y`, и не-число по нему НЕ идёт;
//   * `test ah,0x5` с `jnp` (0x006537ED) — зеркало предыдущего: уходит
//     строгое «меньше», «несравнимы» остаётся;
//   * `test ah,0x44` с `jp` (0x006C9483) — остаётся одно «равно», и
//     не-число сквозь него проходит: `along == 0`.
//
// Округлений посреди выражения одиннадцать, и каждое — `fst`/`fstp` в слот,
// из которого читает то, что ниже: 0x00651305 (удвоенная средняя),
// 0x00651322 (передний конец), 0x0065132C (его величина), 0x00651366
// (зажатый передний конец), 0x006C94BB (вход луча), 0x00463C01 (третья
// составляющая векторного произведения), 0x00463C0D и 0x00463C29 (первая и
// третья суммы), 0x006C34B8 (изгиб кривой), 0x006C3A9D (шаг вниз),
// 0x006C3AA0..0x006C3AC0 (три из четырёх шагов вбок).
//
// Ответ у двух тел шире объявленного типа: `InterpolateKeyedTable` кончает
// на `fadd` и `ret 0x4` по двум своим путям, `EaseWithPivot` — на `fdiv` и
// `ret` по двум своим. Сверяются они во всю ширину регистра.

namespace nfs::math {

bool NFS_THISCALL AverageWeightedPoints(void* self);
void NFS_THISCALL tCubic1D_ClampSecondDerivative(void* self, float limit);
bool ClipRayAgainstSlab(float* nearOut, float* farOut, const float* plane,
                        const float* origin, const float* direction);
void CombineQuaternions(float* result, const float* first,
                        const float* second);
long double NFS_THISCALL InterpolateKeyedTable(const void* self, float key);
void NFS_THISCALL RaiseFlagWhenRateExceeds(void* self, float step);
long double EaseWithPivot(float value, float strength);
void FillSixteenTapOffsets(unsigned width, unsigned height, void* out);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

Twin<0x200> g_self;
Twin<0x100> g_a;
Twin<0x100> g_b;
Twin<0x100> g_c;
Twin<0x140> g_out;
Twin<0x140> g_left;
Twin<0x140> g_right;

void ResetAll() {
    g_self.Fill(0xcd);
    g_a.Fill(0xa5);
    g_b.Fill(0x5a);
    g_c.Fill(0x93);
    g_out.Fill(0x3c);
    g_left.Fill(0x6b);
    g_right.Fill(0xb6);
}

// Ответ снимается во всю ширину регистра сопроцессора, а не в ширину типа:
// оригинал кончает на `fadd` или `fdiv`, и что осталось в st(0), то и есть
// ответ. Сузив обе стороны до float, стенд округлит нашу сам и погасит ровно
// то расхождение, ради которого спрашивает. Значащих байт у `long double` на
// i386 десять, остальные два — набивка до выравнивания.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareWords(label, &ours, &theirs, 10);
}

using WideTable = long double NFS_THISCALL(const void*, float);
using WideEase = long double(float, float);

// Обычные числа: там, где на входе не-число делает ответом не-число всё,
// ветка ниже не проверяется вовсе.
const float kPlain[] = {0.0f,   1.0f,   -1.0f, 0.5f,  -0.25f, 3.0f,
                        -7.5f,  100.0f, 1e-8f, 1e8f,  0.1f,   -0.3f,
                        1e-30f, 1e30f,  0.75f, -2.5f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

template <unsigned Size>
float* Floats(Twin<Size>& block, bool ours) {
    return reinterpret_cast<float*>(ours ? block.Ours() : block.Theirs());
}

// Положить одно и то же число по адресу игры у обеих сторон: глобаль в
// стенде одна на двоих, и порядок вызовов её не сохраняет.
void SeedGlobal(unsigned address, float value) {
    *reinterpret_cast<float*>(address) = value;
}

float ReadGlobal(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// ---------------------------------------------------------- 0x00696E50

// Кольцо детей замкнуто на сторожа `self+0xC0`. Вес каждого — три стороны
// его коробки, помноженные на восьмёрку, и второй бит флага решает, идёт ли
// ребёнок в счёт вовсе. Три суммы кладутся до обхода и остаются лежать
// незашкалированными, когда итог не вышел положительным.
int AverageWeightedPointsCase() {
    using Fn = bool NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00696e50);

    Twin<0x100>* const nodes[] = {&g_a, &g_b, &g_c};

    int bad = 0;
    unsigned label = 0;
    for (unsigned count = 0; count <= 3; ++count) {
        for (unsigned flags = 0; flags < 8; ++flags) {
            for (unsigned base = 0; base < kQuietValueCount; ++base) {
                ResetAll();
                if (count == 0) {
                    g_self.SeedPointer(0xc0, g_self, 0xc0);
                } else {
                    g_self.SeedPointer(0xc0, *nodes[0]);
                    for (unsigned i = 0; i < count; ++i) {
                        if (i + 1 < count) {
                            nodes[i]->SeedPointer(0x00, *nodes[i + 1]);
                        } else {
                            nodes[i]->SeedPointer(0x00, g_self, 0xc0);
                        }
                        nodes[i]->SeedByte(
                            0x44, static_cast<unsigned char>((flags >> i) & 1
                                                                 ? 0x02
                                                                 : 0x01));
                        for (unsigned f = 0; f < 3; ++f) {
                            nodes[i]->Seed(
                                0x18 + f * 4,
                                kQuietValues[(base + i * 3 + f) %
                                             kQuietValueCount]);
                            nodes[i]->Seed(
                                0x28 + f * 4,
                                kQuietValues[(base + i * 5 + f * 7) %
                                             kQuietValueCount]);
                        }
                    }
                }

                const bool ours = nfs::math::AverageWeightedPoints(
                    g_self.Ours());
                const bool theirs = original(g_self.Theirs());

                char name[64];
                snprintf(name, sizeof name, "AverageWeightedPoints[%u]",
                         label);
                bad += CompareBool("AverageWeightedPoints", label++, ours,
                                   theirs);
                bad += g_self.Compare(name);
                for (unsigned i = 0; i < count; ++i) {
                    bad += nodes[i]->Compare(name);
                }
            }
        }
    }

    // Те же кольца на десятичных долях: на точных двоичных числах разница в
    // ширине промежуточного значения не слышна вовсе.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        ResetAll();
        g_self.SeedPointer(0xc0, g_a);
        g_a.SeedPointer(0x00, g_b);
        g_b.SeedPointer(0x00, g_c);
        g_c.SeedPointer(0x00, g_self, 0xc0);
        for (unsigned i = 0; i < 3; ++i) {
            nodes[i]->SeedByte(0x44, 0x02);
            for (unsigned f = 0; f < 3; ++f) {
                nodes[i]->Seed(0x18 + f * 4,
                               kPlain[(base + i * 3 + f) % kPlainCount]);
                nodes[i]->Seed(0x28 + f * 4,
                               kPlain[(base + i * 5 + f * 7) % kPlainCount]);
            }
        }

        const bool ours = nfs::math::AverageWeightedPoints(g_self.Ours());
        const bool theirs = original(g_self.Theirs());

        char name[64];
        snprintf(name, sizeof name, "AverageWeightedPoints[%u]", label);
        bad += CompareBool("AverageWeightedPoints", label++, ours, theirs);
        bad += g_self.Compare(name);
        for (unsigned i = 0; i < 3; ++i) { bad += nodes[i]->Compare(name); }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006512F0

// Квадратичная, прочитанная у обоих концов своего же пролёта. Ни один конец
// не переступил предела — не пишется ничего; переступил хоть один — пишутся
// оба поля.
int ClampEndsAndSolveQuadraticCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006512f0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned limit = 0; limit < kQuietValueCount; ++limit) {
            ResetAll();
            g_self.Seed(0x10, kQuietValues[base]);
            g_self.Seed(0x14, kQuietValues[(base + 5) % kQuietValueCount]);
            g_self.Seed(0x24, kQuietValues[(base + 9) % kQuietValueCount]);

            nfs::math::tCubic1D_ClampSecondDerivative(g_self.Ours(),
                                                  kQuietValues[limit]);
            original(g_self.Theirs(), kQuietValues[limit]);

            char name[64];
            snprintf(name, sizeof name, "tCubic1D_ClampSecondDerivative[%u]",
                     label++);
            bad += g_self.Compare(name);
        }
    }

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned limit = 0; limit < kPlainCount; ++limit) {
            ResetAll();
            g_self.Seed(0x10, kPlain[base]);
            g_self.Seed(0x14, kPlain[(base + 5) % kPlainCount]);
            g_self.Seed(0x24, kPlain[(base + 9) % kPlainCount]);

            nfs::math::tCubic1D_ClampSecondDerivative(g_self.Ours(),
                                                  kPlain[limit]);
            original(g_self.Theirs(), kPlain[limit]);

            char name[64];
            snprintf(name, sizeof name, "tCubic1D_ClampSecondDerivative[%u]",
                     label++);
            bad += g_self.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006C9440

// Луч и плита, которую плоскость делает из своей четвёртой составляющей.
// Вход и выход выбираются ДВУМЯ разными сравнениями, а не одним и его
// отрицанием, и на несравнимой паре обе выборки уходят на один и тот же
// конец — тот, что посчитан вторым.
int ClipRayAgainstSlabCase() {
    using Fn = bool(float*, float*, const float*, const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c9440);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned turn = 0; turn < kQuietValueCount; ++turn) {
            ResetAll();
            for (unsigned i = 0; i < 4; ++i) {
                g_left.Seed(i * 4,
                            kQuietValues[(base + i * 3) % kQuietValueCount]);
                g_left.Seed(0x20 + i * 4,
                            kQuietValues[(turn + i * 5) % kQuietValueCount]);
                g_left.Seed(0x40 + i * 4,
                            kQuietValues[(base + turn + i) % kQuietValueCount]);
            }

            float* const oursNear = Floats(g_out, true);
            float* const oursFar = oursNear + 1;
            float* const theirsNear = Floats(g_out, false);
            float* const theirsFar = theirsNear + 1;

            const bool ours = nfs::math::ClipRayAgainstSlab(
                oursNear, oursFar, Floats(g_left, true),
                Floats(g_left, true) + 8, Floats(g_left, true) + 16);
            const bool theirs = original(theirsNear, theirsFar,
                                         Floats(g_left, false),
                                         Floats(g_left, false) + 8,
                                         Floats(g_left, false) + 16);

            char name[64];
            snprintf(name, sizeof name, "ClipRayAgainstSlab[%u]", label);
            bad += CompareBool("ClipRayAgainstSlab", label++, ours, theirs);
            bad += g_out.Compare(name);
            bad += g_left.Compare(name);
        }
    }

    // Плоскость, ровно параллельная лучу: единственный путь, где ответом
    // становятся нуль и заготовленное слово, — и там же лежит маска 0x41 с
    // `jp`, по которой не-число уходит вместе с «больше».
    const float kParallelOffsets[] = {0.0f,   1.0f,  -1.0f, kNaN,
                                      kInf,   kNegInf, 0.1f, -0.1f};
    for (unsigned o = 0; o < sizeof kParallelOffsets / sizeof *kParallelOffsets;
         ++o) {
        for (unsigned t = 0;
             t < sizeof kParallelOffsets / sizeof *kParallelOffsets; ++t) {
            ResetAll();
            // Плоскость и направление ортогональны: скалярное произведение
            // выходит точным нулём.
            g_left.Seed(0x00, 1.0f);
            g_left.Seed(0x04, 0.0f);
            g_left.Seed(0x08, 0.0f);
            g_left.Seed(0x0c, kParallelOffsets[o]);
            g_left.Seed(0x20, 0.0f);
            g_left.Seed(0x24, 0.0f);
            g_left.Seed(0x28, 0.0f);
            g_left.Seed(0x2c, kParallelOffsets[t]);
            g_left.Seed(0x40, 0.0f);
            g_left.Seed(0x44, 1.0f);
            g_left.Seed(0x48, 0.0f);
            g_left.Seed(0x4c, 0.0f);

            const bool ours = nfs::math::ClipRayAgainstSlab(
                Floats(g_out, true), Floats(g_out, true) + 1,
                Floats(g_left, true), Floats(g_left, true) + 8,
                Floats(g_left, true) + 16);
            const bool theirs = original(Floats(g_out, false),
                                         Floats(g_out, false) + 1,
                                         Floats(g_left, false),
                                         Floats(g_left, false) + 8,
                                         Floats(g_left, false) + 16);

            char name[64];
            snprintf(name, sizeof name, "ClipRayAgainstSlab[%u]", label);
            bad += CompareBool("ClipRayAgainstSlab", label++, ours, theirs);
            bad += g_out.Compare(name);
            bad += g_left.Compare(name);
        }
    }

    // Десятичные доли: пара концов, которые почти равны, — единственное
    // место, где округление входа посреди выражения слышно.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned turn = 0; turn < kPlainCount; ++turn) {
            ResetAll();
            for (unsigned i = 0; i < 4; ++i) {
                g_left.Seed(i * 4, kPlain[(base + i * 3) % kPlainCount]);
                g_left.Seed(0x20 + i * 4, kPlain[(turn + i * 5) % kPlainCount]);
                g_left.Seed(0x40 + i * 4,
                            kPlain[(base + turn + i) % kPlainCount]);
            }

            const bool ours = nfs::math::ClipRayAgainstSlab(
                Floats(g_out, true), Floats(g_out, true) + 1,
                Floats(g_left, true), Floats(g_left, true) + 8,
                Floats(g_left, true) + 16);
            const bool theirs = original(Floats(g_out, false),
                                         Floats(g_out, false) + 1,
                                         Floats(g_left, false),
                                         Floats(g_left, false) + 8,
                                         Floats(g_left, false) + 16);

            char name[64];
            snprintf(name, sizeof name, "ClipRayAgainstSlab[%u]", label);
            bad += CompareBool("ClipRayAgainstSlab", label++, ours, theirs);
            bad += g_out.Compare(name);
            bad += g_left.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00463BA0

// Произведение кватернионов. Оригинал вычитывает ОБА скаляра в свой кадр
// первым делом и все девять произведений считает до первой записи, поэтому
// приёмник вправе делить блок с любым из источников и лежать со сдвигом.
int CombineQuaternionsCase() {
    using Fn = void(float*, const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00463ba0);

    // Приёмник свой, приёмник поверх первого, поверх второго и со сдвигом на
    // одно и на два слова внутрь первого.
    const int kPlaces[] = {-1, 0, 1, 2, 3};

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned p = 0; p < sizeof kPlaces / sizeof *kPlaces; ++p) {
            ResetAll();
            for (unsigned i = 0; i < 4; ++i) {
                g_left.Seed(i * 4,
                            kQuietValues[(base + i * 3) % kQuietValueCount]);
                g_right.Seed(i * 4,
                             kQuietValues[(base + i * 7 + 2) %
                                          kQuietValueCount]);
            }

            float* oursOut = Floats(g_out, true);
            float* theirsOut = Floats(g_out, false);
            switch (kPlaces[p]) {
                case 0:
                    oursOut = Floats(g_left, true);
                    theirsOut = Floats(g_left, false);
                    break;
                case 1:
                    oursOut = Floats(g_right, true);
                    theirsOut = Floats(g_right, false);
                    break;
                case 2:
                    oursOut = Floats(g_left, true) + 1;
                    theirsOut = Floats(g_left, false) + 1;
                    break;
                case 3:
                    oursOut = Floats(g_left, true) + 2;
                    theirsOut = Floats(g_left, false) + 2;
                    break;
                default:
                    break;
            }

            nfs::math::CombineQuaternions(oursOut, Floats(g_left, true),
                                          Floats(g_right, true));
            original(theirsOut, Floats(g_left, false), Floats(g_right, false));

            char name[64];
            snprintf(name, sizeof name, "CombineQuaternions[%u]", label++);
            bad += g_out.Compare(name);
            bad += g_left.Compare(name);
            bad += g_right.Compare(name);
        }
    }

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned p = 0; p < sizeof kPlaces / sizeof *kPlaces; ++p) {
            ResetAll();
            for (unsigned i = 0; i < 4; ++i) {
                g_left.Seed(i * 4, kPlain[(base + i * 3) % kPlainCount]);
                g_right.Seed(i * 4, kPlain[(base + i * 7 + 2) % kPlainCount]);
            }

            float* oursOut = Floats(g_out, true);
            float* theirsOut = Floats(g_out, false);
            switch (kPlaces[p]) {
                case 0:
                    oursOut = Floats(g_left, true);
                    theirsOut = Floats(g_left, false);
                    break;
                case 1:
                    oursOut = Floats(g_right, true);
                    theirsOut = Floats(g_right, false);
                    break;
                case 2:
                    oursOut = Floats(g_left, true) + 1;
                    theirsOut = Floats(g_left, false) + 1;
                    break;
                case 3:
                    oursOut = Floats(g_left, true) + 2;
                    theirsOut = Floats(g_left, false) + 2;
                    break;
                default:
                    break;
            }

            nfs::math::CombineQuaternions(oursOut, Floats(g_left, true),
                                          Floats(g_right, true));
            original(theirsOut, Floats(g_left, false), Floats(g_right, false));

            char name[64];
            snprintf(name, sizeof name, "CombineQuaternions[%u]", label++);
            bad += g_out.Compare(name);
            bad += g_left.Compare(name);
            bad += g_right.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00653790

// Таблица пар «ключ и значение» по возрастанию ключа. Ходит по ней обход,
// который на несравнимом ключе шагает ДАЛЬШЕ, а не останавливается, и
// сдаётся первым значением, если добрёл до конца.
int InterpolateKeyedTableCase() {
    WideTable* const original = nfs::OriginalAt<WideTable>(0x00653790);

    // Пять таблиц: обычная по возрастанию, с почти нулевым пролётом, с
    // не-числом среди ключей, невозрастающая и с одной парой.
    const float kTables[5][12] = {
        {0.0f, 10.0f, 1.0f, 20.0f, 2.0f, 40.0f, 3.0f, 80.0f, 4.0f, 160.0f,
         5.0f, 320.0f},
        {0.0f, 10.0f, 0.1f, 20.0f, 0.1f, 40.0f, 3.0f, 80.0f, 4.0f, 160.0f,
         5.0f, 320.0f},
        {0.0f, 10.0f, 1.0f, 20.0f, kNaN, 40.0f, 3.0f, 80.0f, 4.0f, 160.0f,
         5.0f, 320.0f},
        {5.0f, 10.0f, 4.0f, 20.0f, 3.0f, 40.0f, 2.0f, 80.0f, 1.0f, 160.0f,
         0.0f, 320.0f},
        {0.3f, -1.5f, 0.7f, 2.5f, 1.1f, -3.5f, 1.9f, 4.5f, 2.3f, -5.5f, 2.9f,
         6.5f},
    };
    const int kCounts[] = {-1, 0, 1, 2, 3, 6};

    int bad = 0;
    unsigned label = 0;
    for (unsigned t = 0; t < 5; ++t) {
        for (unsigned c = 0; c < sizeof kCounts / sizeof *kCounts; ++c) {
            for (unsigned k = 0; k < kQuietValueCount + kPlainCount; ++k) {
                const float key = k < kQuietValueCount
                                      ? kQuietValues[k]
                                      : kPlain[k - kQuietValueCount];
                ResetAll();
                for (unsigned i = 0; i < 12; ++i) {
                    g_left.Seed(i * 4, kTables[t][i]);
                }
                g_self.SeedPointer(0x00, g_left);
                g_self.SeedWord(0x04, static_cast<unsigned>(kCounts[c]));

                const long double ours =
                    nfs::math::InterpolateKeyedTable(g_self.Ours(), key);
                const long double theirs = original(g_self.Theirs(), key);

                char name[64];
                snprintf(name, sizeof name, "InterpolateKeyedTable[%u]", label);
                bad += CompareWide("InterpolateKeyedTable", label++, ours,
                                   theirs);
                bad += g_self.Compare(name);
                bad += g_left.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0068E220

// Накопленное за шаг против потраченного. Носитель отрицательного числа
// оборачивается сменой знака, а не величиной, и не-число сквозь эту смену НЕ
// идёт: маска 0x5 с `jp` оставляет на своей ветке одно строгое «меньше».
int RaiseFlagWhenRateExceedsCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0068e220);

    if (!MakeWritable(0x008f8a90, 0x10) || !MakeWritable(0x008f8fe0, 0x10)) {
        printf("    RaiseFlagWhenRateExceeds: глобали не открылись на запись\n");
        return 1;
    }

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        for (unsigned index = 0; index < 3; ++index) {
            for (unsigned s = 0; s < kQuietValueCount; ++s) {
                ResetAll();
                SeedGlobal(0x008f8a90,
                           kQuietValues[(base + 1) % kQuietValueCount]);
                SeedGlobal(0x008f8a94,
                           kQuietValues[(base + 4) % kQuietValueCount]);
                SeedGlobal(0x008f8fe0,
                           kQuietValues[(base + 6) % kQuietValueCount]);
                SeedGlobal(0x008f8fe4,
                           kQuietValues[(base + 8) % kQuietValueCount]);

                for (unsigned i = 0; i < 8; ++i) {
                    g_left.Seed(i * 4,
                                kQuietValues[(base + i * 3) %
                                             kQuietValueCount]);
                }
                g_a.SeedPointer(0x08, g_left);
                g_self.SeedPointer(0x104, g_a);
                g_self.SeedWord(0x10c, index);
                g_self.Seed(0xc4, kQuietValues[(base + 2) % kQuietValueCount]);
                g_self.Seed(0xc8, kQuietValues[(base + 5) % kQuietValueCount]);
                g_self.Seed(0xcc, kQuietValues[(base + 7) % kQuietValueCount]);
                g_self.Seed(0xd0, kQuietValues[(base + 9) % kQuietValueCount]);

                nfs::math::RaiseFlagWhenRateExceeds(g_self.Ours(),
                                                    kQuietValues[s]);
                original(g_self.Theirs(), kQuietValues[s]);

                char name[64];
                snprintf(name, sizeof name, "RaiseFlagWhenRateExceeds[%u]",
                         label++);
                bad += g_self.Compare(name);
                bad += g_a.Compare(name);
                bad += g_left.Compare(name);
            }
        }
    }

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned s = 0; s < kPlainCount; ++s) {
            ResetAll();
            SeedGlobal(0x008f8a90, kPlain[(base + 1) % kPlainCount]);
            SeedGlobal(0x008f8a94, kPlain[(base + 4) % kPlainCount]);
            SeedGlobal(0x008f8fe0, kPlain[(base + 6) % kPlainCount]);
            SeedGlobal(0x008f8fe4, kPlain[(base + 8) % kPlainCount]);

            for (unsigned i = 0; i < 8; ++i) {
                g_left.Seed(i * 4, kPlain[(base + i * 3) % kPlainCount]);
            }
            g_a.SeedPointer(0x08, g_left);
            g_self.SeedPointer(0x104, g_a);
            g_self.SeedWord(0x10c, base % 3);
            g_self.Seed(0xc4, kPlain[(base + 2) % kPlainCount]);
            g_self.Seed(0xc8, kPlain[(base + 5) % kPlainCount]);
            g_self.Seed(0xcc, kPlain[(base + 7) % kPlainCount]);
            g_self.Seed(0xd0, kPlain[(base + 9) % kPlainCount]);

            nfs::math::RaiseFlagWhenRateExceeds(g_self.Ours(), kPlain[s]);
            original(g_self.Theirs(), kPlain[s]);

            char name[64];
            snprintf(name, sizeof name, "RaiseFlagWhenRateExceeds[%u]",
                     label++);
            bad += g_self.Compare(name);
            bad += g_a.Compare(name);
            bad += g_left.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006C3440

// Кривая отклика с осью, которую игра держит в отдельном слове и чинит по
// дороге. Чинится ось строго меньшей десятой, а ветвь выбирается строго
// меньшим оси, и не-число ни туда, ни туда не идёт. Ответ по обеим кривым
// остаётся в st(0) неокруглённым.
int EaseWithPivotCase() {
    WideEase* const original = nfs::OriginalAt<WideEase>(0x006c3440);

    if (!MakeWritable(0x008f9b0c, 0x10)) {
        printf("    EaseWithPivot: глобаль не открылась на запись\n");
        return 1;
    }

    const float kPivots[] = {0.0f,  kNegZero, 0.05f, 0.1f, 0.5f,
                             1.0f,  2.0f,     -0.5f, kNaN, kInf,
                             kNegInf, 0.09999f, 0.100001f};
    const unsigned kPivotCount = sizeof kPivots / sizeof *kPivots;

    int bad = 0;
    unsigned label = 0;
    for (unsigned p = 0; p < kPivotCount; ++p) {
        for (unsigned v = 0; v < kQuietValueCount + kPlainCount; ++v) {
            const float value = v < kQuietValueCount
                                    ? kQuietValues[v]
                                    : kPlain[v - kQuietValueCount];
            for (unsigned s = 0; s < kQuietValueCount + kPlainCount; ++s) {
                const float strength = s < kQuietValueCount
                                           ? kQuietValues[s]
                                           : kPlain[s - kQuietValueCount];

                SeedGlobal(0x008f9b0c, kPivots[p]);
                const long double ours =
                    nfs::math::EaseWithPivot(value, strength);
                const float oursPivot = ReadGlobal(0x008f9b0c);

                SeedGlobal(0x008f9b0c, kPivots[p]);
                const long double theirs = original(value, strength);
                const float theirsPivot = ReadGlobal(0x008f9b0c);

                bad += CompareWide("EaseWithPivot", label, ours, theirs);
                bad += ::nfs::diff::CompareOne("EaseWithPivot.pivot", label++,
                                               oursPivot, theirsPivot);
            }
        }
    }

    // Сама ось на границе: значение ровно на ней, чуть выше и чуть ниже.
    const float kAround[] = {0.09999f, 0.1f, 0.100001f, 0.3f, 0.5f, 0.7f};
    for (unsigned p = 0; p < sizeof kAround / sizeof *kAround; ++p) {
        for (unsigned v = 0; v < sizeof kAround / sizeof *kAround; ++v) {
            for (unsigned s = 0; s < kPlainCount; ++s) {
                SeedGlobal(0x008f9b0c, kAround[p]);
                const long double ours =
                    nfs::math::EaseWithPivot(kAround[v], kPlain[s]);
                const float oursPivot = ReadGlobal(0x008f9b0c);

                SeedGlobal(0x008f9b0c, kAround[p]);
                const long double theirs = original(kAround[v], kPlain[s]);
                const float theirsPivot = ReadGlobal(0x008f9b0c);

                bad += CompareWide("EaseWithPivot", label, ours, theirs);
                bad += ::nfs::diff::CompareOne("EaseWithPivot.pivot", label++,
                                               oursPivot, theirsPivot);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006C3A60

// Шестнадцать смещений выборки по слоту в шестнадцать байт. Обе стороны
// прямоугольника читаются БЕЗ знака, поэтому у оригинала стои́т поправка на
// 2^32, а шаг вниз округляется, шаг вбок — нет.
int FillSixteenTapOffsetsCase() {
    using Fn = void(unsigned, unsigned, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c3a60);

    const unsigned kSides[] = {0u,   1u,          2u,          3u,
                               4u,   16u,         64u,         1024u,
                               1023u, 0x7fffffffu, 0x80000000u, 0xffffffffu};
    const unsigned kSideCount = sizeof kSides / sizeof *kSides;

    int bad = 0;
    unsigned label = 0;
    for (unsigned w = 0; w < kSideCount; ++w) {
        for (unsigned h = 0; h < kSideCount; ++h) {
            ResetAll();
            nfs::math::FillSixteenTapOffsets(kSides[w], kSides[h],
                                             g_out.Ours());
            original(kSides[w], kSides[h], g_out.Theirs());

            char name[64];
            snprintf(name, sizeof name, "FillSixteenTapOffsets[%u]", label++);
            bad += g_out.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00696e50, "AverageWeightedPoints", AverageWeightedPointsCase);
NFS_DIFF_CASE(0x006512f0, "tCubic1D_ClampSecondDerivative",
              ClampEndsAndSolveQuadraticCase);
NFS_DIFF_CASE(0x006c9440, "ClipRayAgainstSlab", ClipRayAgainstSlabCase);
NFS_DIFF_CASE(0x00463ba0, "CombineQuaternions", CombineQuaternionsCase);
NFS_DIFF_CASE(0x00653790, "InterpolateKeyedTable", InterpolateKeyedTableCase);
NFS_DIFF_CASE(0x0068e220, "RaiseFlagWhenRateExceeds",
              RaiseFlagWhenRateExceedsCase);
NFS_DIFF_CASE(0x006c3440, "EaseWithPivot", EaseWithPivotCase);
NFS_DIFF_CASE(0x006c3a60, "FillSixteenTapOffsets", FillSixteenTapOffsetsCase);
