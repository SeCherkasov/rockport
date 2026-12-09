#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom.cpp — тринадцати подмен полосы: произведение
// кватернионов, две пробы обмотки, два роста коробки, обратное жёсткое
// преобразование и три функции, читающие состояние игры через указатели.
//
// Ни одна из тринадцати не зовёт наружу. Три просятся сюда сильнее прочих.
//
// `RefreshRecordLevel` (`0x008218a0`) — единственная в полосе, кто ходит по
// таблице записей через глобаль (`0x009c21f4`) и по дороге переводит число в
// индекс инструкцией `fistp`, а не приведением: приведение отсекает, а
// `fistp` округляет по текущему режиму, и индекс расходится на единицу в
// половине случаев. Проверить это можно только на одних данных.
//
// `GrowBoxCorners` (`0x0045fbd0`) — первая координата нижнего угла проходит
// через стек сопроцессора, а остальные пять кладутся сырыми словами. Разница
// видна ровно на сигнальном NaN, и потому он здесь в наборе.
//
// `PickApproachBlend` (`0x006927a0`) выбирает предел по флагу и режиму
// вместе, и эти двое не независимы: режим сам по себе выбирает второй предел,
// флаг сам по себе — нет. Полярность такой пары `make polarity` не ловит.

namespace nfs::math {

float PickApproachBlend(char flag, int mode, float rate, float base,
                        float measured, float divisor);
void NFS_THISCALL ClearFlagWithinSphere(void* self, const float* point,
                                        float radius);
void RefreshRecordLevel(unsigned index);
void GrowRange2D(float* low, float* high, const float* point, float margin);
void NFS_STDCALL TriangleNormal(const float* first, const float* origin,
                                const float* second, float* result);
void GrowBoxCorners(float* low, float* high, const float* point);
void NFS_THISCALL UnpackBoxCorners(const void* self, float* high, float* low);
void NFS_THISCALL InvertRigidTransform(const void* self, float* result);
bool PointInsideWindingNegative(const float* point, const void* triangle);
bool PointInsideWindingPositive(const float* point, const void* triangle);
void MultiplyQuaternions(const float* left, const float* right, float* result);
void ComposeTransform(void* result, const void* rows,
                      const float* translation);
void NFS_THISCALL PublishClampedRatio(void* self, unsigned);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::CompareOne;
using ::nfs::diff::Constant;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

Twin<0x400> g_object;
Twin<0x400> g_blockA;
Twin<0x400> g_blockB;
Twin<0x400> g_blockC;

void ResetAll() {
    g_object.Fill(0xcd);
    g_blockA.Fill(0xa5);
    g_blockB.Fill(0x5a);
    g_blockC.Fill(0x3c);
}

const unsigned kArray = 0x80;

template <unsigned Size>
float* Array(Twin<Size>& block, bool ours) {
    return reinterpret_cast<float*>(
        static_cast<char*>(ours ? block.Ours() : block.Theirs()) + kArray);
}

template <unsigned Size>
void SeedVector(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4,
                   kValues[(base + index * 3) % kValueCount]);
    }
}

template <unsigned Size>
void SeedQuiet(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4,
                   kQuietValues[(base + index * 3) % kQuietValueCount]);
    }
}

const float kPlain[] = {0.0f, 1.0f,   -1.0f,  0.5f,  -0.25f,
                        3.0f, -7.5f,  100.0f, 1e-8f, 1e8f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

template <unsigned Size>
void SeedPlain(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4, kPlain[(base + index * 3) % kPlainCount]);
    }
}

// ---------------------------------------------------------- 0x006927A0

int PickApproachBlendCase() {
    using Fn = float(char, int, float, float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006927a0);

    const char flags[] = {0, 1, -1};
    const int modes[] = {0, 1, 2, 3, 5, -1};
    const float rates[] = {0.0f, kNegZero, 1.0f, -1.0f, 0.25f, kNaN, kInf};
    const float divisors[] = {1.0f, 0.0f, -2.0f, 1e-30f, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned f = 0; f < sizeof(flags) / sizeof(flags[0]); ++f) {
        for (unsigned m = 0; m < sizeof(modes) / sizeof(modes[0]); ++m) {
            for (unsigned r = 0; r < sizeof(rates) / sizeof(rates[0]); ++r) {
                for (unsigned d = 0;
                     d < sizeof(divisors) / sizeof(divisors[0]); ++d) {
                    for (unsigned i = 0; i < kPlainCount; ++i) {
                        const float base = kPlain[i];
                        const float measured =
                            kPlain[(i + 4) % kPlainCount];
                        const float ours = nfs::math::PickApproachBlend(
                            flags[f], modes[m], rates[r], base, measured,
                            divisors[d]);
                        const float theirs =
                            original(flags[f], modes[m], rates[r], base,
                                     measured, divisors[d]);
                        bad += CompareOne("PickApproachBlend", label++, ours,
                                          theirs);
                    }
                }
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005E4850

int ClearFlagWithinSphereCase() {
    using Fn = void NFS_THISCALL(void*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x005e4850);

    // Только записи вида 0xc участвуют; остальные обязаны остаться нетронутыми,
    // и без них разбор не пройдёт по ветке пропуска ни разу.
    const short kinds[] = {0xc, 0xd, 0xc, 0x0};
    const float radii[] = {0.0f, kNegZero, 1.0f, -1.0f, 100.0f, kNaN, kInf};

    int bad = 0;
    unsigned label = 0;
    for (unsigned count = 0; count <= 4; ++count) {
        for (unsigned r = 0; r < sizeof(radii) / sizeof(radii[0]); ++r) {
            for (unsigned i = 0; i < kPlainCount; ++i) {
                ResetAll();
                g_object.SeedWord(0x2bc, count);
                g_object.SeedPointer(0x2c4, g_blockA, kArray);
                for (unsigned e = 0; e < 4; ++e) {
                    g_blockA.SeedPointer(kArray + e * 4, g_blockB,
                                         0x40 + e * 0x40);
                    g_blockB.SeedShort(0x40 + e * 0x40, kinds[e]);
                    g_blockB.SeedByte(0x42 + e * 0x40, 0xff);
                    for (unsigned slot = 0; slot < 3; ++slot) {
                        g_blockB.Seed(0x50 + e * 0x40 + slot * 4,
                                      kPlain[(i + e + slot) % kPlainCount]);
                    }
                }
                for (unsigned slot = 0; slot < 3; ++slot) {
                    g_blockC.Seed(kArray + slot * 4,
                                  kPlain[(i + slot * 2) % kPlainCount]);
                }

                nfs::math::ClearFlagWithinSphere(
                    g_object.Ours(), Array(g_blockC, true), radii[r]);
                original(g_object.Theirs(), Array(g_blockC, false), radii[r]);

                char name[64];
                snprintf(name, sizeof name, "ClearFlagWithinSphere[%u]",
                         label++);
                bad += g_object.Compare(name);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x008218A0

int RefreshRecordLevelCase() {
    using Fn = void(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x008218a0);

    if (!MakeWritable(0x009c21f4u, 0x40u)) {
        return 1;
    }

    // Уровень умножается на 127 и уходит в индекс байтовой кривой, поэтому
    // сомножители держатся малыми нарочно: индекс обязан оставаться внутри
    // блока у обеих сторон, а вопрос разбора — округление `fistp`, а не
    // выход за границу.
    const short words[] = {0, 1, -1, 7, 100, -100};
    const signed char bytes[] = {0, 1, -1, 3, 100, -128};
    const float scales[] = {0.0f, 1.0f, -1.0f, 0.5f, 0.125f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned curves = 0; curves < 4; ++curves) {
        for (unsigned w = 0; w < sizeof(words) / sizeof(words[0]); ++w) {
            for (unsigned b = 0; b < sizeof(bytes) / sizeof(bytes[0]); ++b) {
                for (unsigned s = 0;
                     s < sizeof(scales) / sizeof(scales[0]); ++s) {
                    ResetAll();
                    // Запись лежит не в начале таблицы: индекс тоже проверка.
                    const unsigned index = (w + b) % 3;
                    g_blockA.SeedShort(index * 0x90 + 0x42, words[w]);
                    g_blockA.SeedByte(index * 0x90 + 0x2b,
                                      static_cast<unsigned char>(bytes[b]));
                    g_blockA.Seed(index * 0x90 + 0x38, scales[s]);
                    g_blockA.SeedByte(index * 0x90 + 0x6b,
                                      static_cast<unsigned char>(7 + b));
                    if ((curves & 1) != 0) {
                        g_blockA.SeedPointer(index * 0x90 + 0x7c, g_blockB,
                                             kArray);
                    } else {
                        g_blockA.SeedNull(index * 0x90 + 0x7c);
                    }
                    if ((curves & 2) != 0) {
                        g_blockA.SeedPointer(index * 0x90 + 0x74, g_blockC,
                                             kArray);
                    } else {
                        g_blockA.SeedNull(index * 0x90 + 0x74);
                    }
                    for (unsigned slot = 0; slot < 0x100; slot += 4) {
                        g_blockB.SeedWord(slot, 0x7f01ff80u + slot);
                        g_blockC.SeedWord(slot, 0x0180ff7fu + slot);
                    }

                    *reinterpret_cast<void**>(0x009c21f4u) = g_blockA.Ours();
                    nfs::math::RefreshRecordLevel(index);
                    *reinterpret_cast<void**>(0x009c21f4u) = g_blockA.Theirs();
                    original(index);

                    char name[64];
                    snprintf(name, sizeof name, "RefreshRecordLevel[%u]",
                             label++);
                    bad += g_blockA.Compare(name);
                    bad += g_blockB.Compare(name);
                    bad += g_blockC.Compare(name);
                }
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045F8D0

int GrowRange2DCase() {
    using Fn = void(float*, float*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f8d0);

    const float margins[] = {0.0f, kNegZero, 1.0f, -1.0f, kInf, kNaN};

    int bad = 0;
    unsigned label = 0;
    // Набор здесь без сигнального NaN: и запас, и точка приходят в **одно**
    // вычитание, и при не-числе с обеих сторон ответ выбирает сопроцессор по
    // тому, какой операнд приёмник. У вычитания порядок операндов не свободен,
    // но выбор между `fsub` и `fsubr` делает распределитель регистров, а не
    // текст, и закрепить его из C++ нечем. Различие ровно в нагрузке NaN;
    // почему это не считается расхождением, написано в `twin.h`.
    for (unsigned m = 0; m < sizeof(margins) / sizeof(margins[0]); ++m) {
        for (unsigned place = 0; place < 2; ++place) {
            for (unsigned i = 0; i < kQuietValueCount; ++i) {
                ResetAll();
                SeedQuiet(g_blockA, i, 2);
                SeedQuiet(g_blockB, i + 4, 2);
                SeedQuiet(g_blockC, i + 8, 2);

                float* const oursLow = Array(g_blockA, true);
                float* const theirsLow = Array(g_blockA, false);
                float* const oursHigh =
                    place == 1 ? oursLow : Array(g_blockB, true);
                float* const theirsHigh =
                    place == 1 ? theirsLow : Array(g_blockB, false);

                nfs::math::GrowRange2D(oursLow, oursHigh, Array(g_blockC, true),
                                       margins[m]);
                original(theirsLow, theirsHigh, Array(g_blockC, false),
                         margins[m]);

                char name[64];
                snprintf(name, sizeof name, "GrowRange2D[%u]", label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0049C800

int TriangleNormalCase() {
    using Fn = void NFS_STDCALL(const float*, const float*, const float*,
                                float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0049c800);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            for (unsigned j = 0; j < 3; ++j) {
                ResetAll();
                if (pass == 0) {
                    for (unsigned slot = 0; slot < 3; ++slot) {
                        g_blockA.Seed(kArray + slot * 4,
                                      kQuietValues[(i + slot) %
                                                   kQuietValueCount]);
                        g_blockB.Seed(kArray + slot * 4,
                                      kQuietValues[(i + j + slot * 2) %
                                                   kQuietValueCount]);
                        g_blockC.Seed(kArray + slot * 4,
                                      kQuietValues[(i + j * 3 + slot) %
                                                   kQuietValueCount]);
                    }
                } else {
                    SeedPlain(g_blockA, i, 3);
                    SeedPlain(g_blockB, i + j, 3);
                    SeedPlain(g_blockC, i + j * 3, 3);
                }

                nfs::math::TriangleNormal(
                    Array(g_blockA, true), Array(g_blockB, true),
                    Array(g_blockC, true), Array(g_object, true));
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockC, false), Array(g_object, false));

                char name[64];
                snprintf(name, sizeof name, "TriangleNormal[%u]", label++);
                bad += g_object.Compare(name);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045FBD0

int GrowBoxCornersCase() {
    using Fn = void(float*, float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045fbd0);

    int bad = 0;
    unsigned label = 0;
    // Сигнальный NaN здесь в наборе нарочно: первая координата нижнего угла
    // проходит через сопроцессор, остальные пять — сырыми словами, и разница
    // между этими двумя дорогами видна только на нём.
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < 5; ++j) {
            ResetAll();
            SeedVector(g_blockA, i, 3);
            SeedVector(g_blockB, i + j, 3);
            SeedVector(g_blockC, i + j * 4, 3);

            nfs::math::GrowBoxCorners(Array(g_blockA, true),
                                      Array(g_blockB, true),
                                      Array(g_blockC, true));
            original(Array(g_blockA, false), Array(g_blockB, false),
                     Array(g_blockC, false));

            char name[64];
            snprintf(name, sizeof name, "GrowBoxCorners[%u]", label++);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x007220B0

int UnpackBoxCornersCase() {
    using Fn = void NFS_THISCALL(const void*, float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007220b0);

    const signed char extents[] = {0, 1, -1, 127, -128, 64};

    int bad = 0;
    unsigned label = 0;
    for (unsigned e = 0; e < sizeof(extents) / sizeof(extents[0]); ++e) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            for (unsigned slot = 0; slot < 3; ++slot) {
                g_object.Seed(slot * 4, kValues[(i + slot * 3) % kValueCount]);
                g_object.SeedByte(
                    0xc + slot,
                    static_cast<unsigned char>(
                        extents[(e + slot) % (sizeof(extents) /
                                              sizeof(extents[0]))]));
            }

            nfs::math::UnpackBoxCorners(g_object.Ours(), Array(g_blockA, true),
                                        Array(g_blockB, true));
            original(g_object.Theirs(), Array(g_blockA, false),
                     Array(g_blockB, false));

            char name[64];
            snprintf(name, sizeof name, "UnpackBoxCorners[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00493670

int InvertRigidTransformCase() {
    using Fn = void NFS_THISCALL(const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00493670);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            ResetAll();
            for (unsigned slot = 0; slot < 16; ++slot) {
                g_object.Seed(slot * 4,
                              pass == 0
                                  ? kQuietValues[(i + slot) % kQuietValueCount]
                                  : kPlain[(i + slot) % kPlainCount]);
            }

            nfs::math::InvertRigidTransform(g_object.Ours(),
                                            Array(g_blockA, true));
            original(g_object.Theirs(), Array(g_blockA, false));

            char name[64];
            snprintf(name, sizeof name, "InvertRigidTransform[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00762DE0 и 0x00762E70

template <bool Positive>
int PointInsideWindingCase() {
    using Fn = bool(const float*, const void*);
    Fn* const original =
        nfs::OriginalAt<Fn>(Positive ? 0x00762e70 : 0x00762de0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                ResetAll();
                // Три вершины по четыре слова подряд.
                for (unsigned slot = 0; slot < 12; ++slot) {
                    g_blockA.Seed(kArray + slot * 4,
                                  pass == 0
                                      ? kValues[(i + j + slot) % kValueCount]
                                      : kPlain[(i + j + slot) % kPlainCount]);
                }
                if (pass == 0) {
                    SeedVector(g_blockB, i + j * 2, 3);
                } else {
                    SeedPlain(g_blockB, i + j * 2, 3);
                }

                const bool ours =
                    Positive ? nfs::math::PointInsideWindingPositive(
                                   Array(g_blockB, true), Array(g_blockA, true))
                             : nfs::math::PointInsideWindingNegative(
                                   Array(g_blockB, true),
                                   Array(g_blockA, true));
                const bool theirs =
                    original(Array(g_blockB, false), Array(g_blockA, false));
                bad += CompareBool(Positive ? "PointInsideWindingPositive"
                                            : "PointInsideWindingNegative",
                                   label++, ours, theirs);
            }
        }
    }
    return bad;
}

int PointInsideWindingNegativeCase() { return PointInsideWindingCase<false>(); }
int PointInsideWindingPositiveCase() { return PointInsideWindingCase<true>(); }

// ---------------------------------------------------------- 0x0048DDF0

int MultiplyQuaternionsCase() {
    using Fn = void(const float*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0048ddf0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                ResetAll();
                for (unsigned slot = 0; slot < 4; ++slot) {
                    g_blockA.Seed(
                        kArray + slot * 4,
                        pass == 0
                            ? kQuietValues[(i + slot) % kQuietValueCount]
                            : kPlain[(i + slot) % kPlainCount]);
                    g_blockB.Seed(
                        kArray + slot * 4,
                        pass == 0
                            ? kQuietValues[(i + j + slot * 2) %
                                           kQuietValueCount]
                            : kPlain[(i + j + slot * 2) % kPlainCount]);
                }

                nfs::math::MultiplyQuaternions(Array(g_blockA, true),
                                               Array(g_blockB, true),
                                               Array(g_blockC, true));
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockC, false));

                char name[64];
                snprintf(name, sizeof name, "MultiplyQuaternions[%u]",
                         label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00466A60

int ComposeTransformCase() {
    using Fn = void(void*, const void*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00466a60);

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        for (unsigned slot = 0; slot < 12; ++slot) {
            g_blockA.SeedWord(slot * 4, 0x40000000u + slot * 0x111u + i);
        }
        SeedVector(g_blockB, i, 3);

        nfs::math::ComposeTransform(g_object.Ours(), g_blockA.Ours(),
                                    Array(g_blockB, true));
        original(g_object.Theirs(), g_blockA.Theirs(), Array(g_blockB, false));

        char name[64];
        snprintf(name, sizeof name, "ComposeTransform[%u]", i);
        bad += g_object.Compare(name);
        bad += g_blockA.Compare(name);
        bad += g_blockB.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x004B5150

int PublishClampedRatioCase() {
    using Fn = void NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b5150);

    const float ratios[] = {0.0f,  kNegZero, 0.01f, 0.018f, 0.02f,
                            0.1f,  0.18f,    0.5f,  -0.5f,  1.0f,
                            kNaN,  kInf,     kNegInf};
    const int modes[] = {0, 1, 3};
    const int counts[] = {0, 3, 7};

    int bad = 0;
    unsigned label = 0;
    for (unsigned r = 0; r < sizeof(ratios) / sizeof(ratios[0]); ++r) {
        for (unsigned m = 0; m < sizeof(modes) / sizeof(modes[0]); ++m) {
            for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
                for (unsigned owned = 0; owned < 2; ++owned) {
                    ResetAll();
                    g_object.Seed(0x190, ratios[r]);
                    g_object.SeedWord(0x258,
                                      static_cast<unsigned>(counts[c]));
                    g_object.SeedPointer(0xd0, g_blockA);
                    g_blockA.SeedWord(0x38, static_cast<unsigned>(modes[m]));
                    g_object.SeedPointer(0x14, g_blockB);
                    g_blockB.SeedPointer(0x34, g_blockC);
                    if (owned != 0) {
                        g_blockC.SeedPointer(0x1d4, g_blockA);
                    } else {
                        g_blockC.SeedNull(0x1d4);
                    }

                    nfs::math::PublishClampedRatio(g_object.Ours(), 0u);
                    original(g_object.Theirs(), 0u);

                    char name[64];
                    snprintf(name, sizeof name, "PublishClampedRatio[%u]",
                             label++);
                    bad += g_object.Compare(name);
                    bad += g_blockA.Compare(name);
                    bad += g_blockB.Compare(name);
                    bad += g_blockC.Compare(name);
                }
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006927a0, "PickApproachBlend", PickApproachBlendCase);
NFS_DIFF_CASE(0x005e4850, "ClearFlagWithinSphere", ClearFlagWithinSphereCase);
NFS_DIFF_CASE(0x008218a0, "RefreshRecordLevel", RefreshRecordLevelCase);
NFS_DIFF_CASE(0x0045f8d0, "GrowRange2D", GrowRange2DCase);
NFS_DIFF_CASE(0x0049c800, "TriangleNormal", TriangleNormalCase);
NFS_DIFF_CASE(0x0045fbd0, "GrowBoxCorners", GrowBoxCornersCase);
NFS_DIFF_CASE(0x007220b0, "UnpackBoxCorners", UnpackBoxCornersCase);
NFS_DIFF_CASE(0x00493670, "InvertRigidTransform", InvertRigidTransformCase);
NFS_DIFF_CASE(0x00762de0, "PointInsideWindingNegative",
              PointInsideWindingNegativeCase);
NFS_DIFF_CASE(0x00762e70, "PointInsideWindingPositive",
              PointInsideWindingPositiveCase);
NFS_DIFF_CASE(0x0048ddf0, "MultiplyQuaternions", MultiplyQuaternionsCase);
NFS_DIFF_CASE(0x00466a60, "ComposeTransform", ComposeTransformCase);
NFS_DIFF_CASE(0x004b5150, "PublishClampedRatio", PublishClampedRatioCase);
