#include "case.h"
#include "core/original.h"
#include "game/math/matrices/matrix.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom9.cpp — двенадцати подмен девятой полосы:
// две почти одинаковые проводки точки через матрицу, две сборки матрицы из
// углов, произведение кватернионов, расстояние до отрезка, выборка по рампе,
// три таймера на глобалях и запись четырёх точек.
//
// Полоса писалась в предположении, что широкое значение выражается
// `long double`, а округлённое — типом `float` у переменной. Первое верно
// только в том смысле, что цель `long double` действительно широкая; второе
// неверно вовсе — при `-O3` названная `float`-переменная не округляет, — и
// оба предположения здесь и проверяются впервые.
//
// Три подмены трогают глобали (`0x0091c194`, `0x0091c198`, `0x0091c19c`,
// `0x0091601c`, `0x00916018`, `0x00916020`, `0x00916024`, `0x00925970`), и
// все они лежат за концом сырых байт `.data`. Обе стороны пишут в одни и те
// же адреса, поэтому разбор таймеров сеет их заново перед каждым вызовом и
// снимает снимок сразу после.

namespace nfs::math {

int NFS_THISCALL SampleIntegerRampBetween(const void* self, float position);
void AccumulateFourthTimesVector(const void* rows, const float* vector,
                                 float* result);
void AdvanceToggleTimers();
void NFS_THISCALL StoreFourPointsAndSpan(void* self, unsigned firstX,
                                         unsigned firstY, unsigned firstZ,
                                         unsigned secondX, unsigned secondY,
                                         unsigned secondZ, unsigned thirdX,
                                         unsigned thirdY, unsigned thirdZ,
                                         unsigned fourthX, unsigned fourthY,
                                         unsigned fourthZ);
void QuaternionFromEulerAngles(const float* angles, float* result);
void NFS_THISCALL TransformPointByMatrix(const void* matrix,
                                         const float* source,
                                         float* destination);
void TransformPointThroughMatrix(const float* source, const void* matrix,
                                 float* destination);
float* NFS_THISCALL PublishQuaternionProduct(const void* self, float* result,
                                             const float* other);
float SquaredDistanceToSegmentXZ(const float* point, const float* origin,
                                 const float* target);
void MakeTurnMatrixFromThree(const float* turns, void* matrix);
long double LargestGapEitherSide(const float* upper, const float* lower,
                           const float* middle);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareInt;
using ::nfs::diff::CompareOne;
using ::nfs::diff::CompareWideOne;
using ::nfs::diff::CompareWords;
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

// Запись четырёх точек уходит по `+0x3870`, поэтому объект под неё отдельный.
Twin<0x3900> g_wide;

Twin<0x200> g_object;
Twin<0x200> g_blockA;
Twin<0x200> g_blockB;

void ResetAll() {
    g_object.Fill(0xcd);
    g_blockA.Fill(0xa5);
    g_blockB.Fill(0x5a);
}

const unsigned kArray = 0x80;

template <unsigned Size>
float* Array(Twin<Size>& block, bool ours) {
    return reinterpret_cast<float*>(
        static_cast<char*>(ours ? block.Ours() : block.Theirs()) + kArray);
}

template <unsigned Size>
void* Base(Twin<Size>& block, bool ours) {
    return static_cast<char*>(ours ? block.Ours() : block.Theirs()) + kArray;
}

template <unsigned Size>
void SeedQuiet(Twin<Size>& block, unsigned base, unsigned count) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4,
                   kQuietValues[(base + index * 3) % kQuietValueCount]);
    }
}

const float kPlain[] = {0.0f,  1.0f,   -1.0f,  0.5f,  -0.25f,
                        3.0f,  -7.5f,  100.0f, 1e-8f, 1e8f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

template <unsigned Size>
void SeedPlain(Twin<Size>& block, unsigned base, unsigned count) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4, kPlain[(base + index * 3) % kPlainCount]);
    }
}

// Углы: и малые, и такие, у которых половина уходит за пределы, где `fsin`
// отказывается считать и оставляет операнд как есть.
const float kAngles[] = {0.0f,   0.25f,  -0.25f, 1.0f,   -1.0f,
                         3.14159265f, 100.0f, -100.0f, 1e18f, 1e30f};
const unsigned kAngleCount = sizeof(kAngles) / sizeof(kAngles[0]);

// ---------------------------------------------------------- 0x004E1350

int SampleIntegerRampBetweenCase() {
    using Fn = int NFS_THISCALL(const void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x004e1350);

    const int counts[] = {0, -1, 1, 2, 5};
    const float lows[] = {0.0f, -1.0f, 10.0f, 0.0f};
    const float highs[] = {1.0f, 1.0f, -10.0f, 0.0f};
    const float positions[] = {-2.0f, -1.0f, 0.0f, 0.25f, 1.0f / 3.0f,
                               0.5f,  0.75f, 1.0f, 2.0f, kNaN, kInf, kNegInf};

    int bad = 0;
    unsigned label = 0;
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        for (unsigned e = 0; e < sizeof(lows) / sizeof(lows[0]); ++e) {
            for (unsigned p = 0;
                 p < sizeof(positions) / sizeof(positions[0]); ++p) {
                ResetAll();
                g_object.SeedWord(0x0c, static_cast<unsigned>(counts[c]));
                g_object.Seed(0x04, lows[e]);
                g_object.Seed(0x08, highs[e]);
                g_object.SeedPointer(0x1c, g_blockA, kArray);
                for (unsigned slot = 0; slot < 8; ++slot) {
                    g_blockA.SeedWord(kArray + slot * 4,
                                      static_cast<unsigned>(slot * 37 - 100));
                }

                const int ours = nfs::math::SampleIntegerRampBetween(
                    g_object.Ours(), positions[p]);
                const int theirs = original(g_object.Theirs(), positions[p]);
                bad += CompareInt("SampleIntegerRampBetween", label++, ours,
                                  theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x004FA510

int TransformFourVectorCase() {
    using Fn = void(const float*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004fa510);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kQuietValueCount; ++i) {
        ResetAll();
        SeedQuiet(g_blockA, i, 4);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_object.Seed(kArray + slot * 4,
                          kQuietValues[(i + slot) % kQuietValueCount]);
        }
        nfs::math::TransformFourVector(Array(g_blockA, true),
                                       Base(g_object, true),
                                       Array(g_blockB, true));
        original(Array(g_blockA, false), Base(g_object, false),
                 Array(g_blockB, false));
        char name[64];
        snprintf(name, sizeof name, "TransformFourVector[%u]", label++);
        bad += g_blockB.Compare(name);
    }
    // На месте: приёмник совпадает с источником — оригинал вычитывает вектор
    // в регистры до первой записи именно ради этого.
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        SeedPlain(g_blockA, i, 4);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_object.Seed(kArray + slot * 4, kPlain[(i + slot) % kPlainCount]);
        }
        nfs::math::TransformFourVector(Array(g_blockA, true),
                                       Base(g_object, true),
                                       Array(g_blockA, true));
        original(Array(g_blockA, false), Base(g_object, false),
                 Array(g_blockA, false));
        char name[64];
        snprintf(name, sizeof name, "TransformFourVector[на месте %u]",
                 label++);
        bad += g_blockA.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C68E0

int AccumulateFourthTimesVectorCase() {
    using Fn = void(const void*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c68e0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kQuietValueCount; ++i) {
        ResetAll();
        SeedQuiet(g_blockA, i, 4);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_object.Seed(kArray + slot * 4,
                          kQuietValues[(i + slot * 2) % kQuietValueCount]);
        }
        nfs::math::AccumulateFourthTimesVector(Base(g_object, true),
                                               Array(g_blockA, true),
                                               Array(g_blockB, true));
        original(Base(g_object, false), Array(g_blockA, false),
                 Array(g_blockB, false));
        char name[64];
        snprintf(name, sizeof name, "AccumulateFourthTimesVector[%u]", label++);
        bad += g_blockB.Compare(name);
    }
    // На месте: приёмник накрывает строки — оригинал читает четвёртое поле
    // строки заново под каждый столбец, и результат таков, каков он есть.
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        SeedPlain(g_blockA, i, 4);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_object.Seed(kArray + slot * 4,
                          kPlain[(i + slot * 2) % kPlainCount]);
        }
        nfs::math::AccumulateFourthTimesVector(Base(g_object, true),
                                               Array(g_blockA, true),
                                               Array(g_object, true));
        original(Base(g_object, false), Array(g_blockA, false),
                 Array(g_object, false));
        char name[64];
        snprintf(name, sizeof name, "AccumulateFourthTimesVector[на месте %u]",
                 label++);
        bad += g_object.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x004FC800

int AdvanceToggleTimersCase() {
    using Fn = void();
    Fn* const original = nfs::OriginalAt<Fn>(0x004fc800);

    const unsigned kGlobals[] = {0x0091c194u, 0x0091c198u, 0x0091c19cu,
                                 0x0091601cu, 0x00916018u, 0x00916020u,
                                 0x00916024u, 0x00925970u};
    for (unsigned index = 0; index < sizeof(kGlobals) / sizeof(kGlobals[0]);
         ++index) {
        if (!MakeWritable(kGlobals[index], 4u)) {
            printf("    AdvanceToggleTimers: не открыть 0x%08x\n",
                   kGlobals[index]);
            return 1;
        }
    }

    // Пороги — 0.5, 0.4 и 0.45; счётчики подбираются вокруг них по обе
    // стороны, чтобы каждая из трёх веток была пройдена и так, и этак.
    const float timers[] = {0.0f,  0.39f, 0.4f,  0.44f, 0.45f,
                            0.49f, 0.5f,  0.51f, 1.0f,  -1.0f, kNaN, kInf};
    const float steps[] = {0.0f, 0.01f, 0.1f, -0.1f, kNaN, 1e30f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned t = 0; t < sizeof(timers) / sizeof(timers[0]); ++t) {
        for (unsigned s = 0; s < sizeof(steps) / sizeof(steps[0]); ++s) {
            unsigned oursSnapshot[7];
            unsigned theirsSnapshot[7];
            for (int side = 0; side < 2; ++side) {
                *reinterpret_cast<float*>(0x0091c194u) = timers[t];
                *reinterpret_cast<float*>(0x0091c198u) =
                    timers[(t + 4) % (sizeof(timers) / sizeof(timers[0]))];
                *reinterpret_cast<float*>(0x0091c19cu) =
                    timers[(t + 8) % (sizeof(timers) / sizeof(timers[0]))];
                *reinterpret_cast<float*>(0x00925970u) = steps[s];
                *reinterpret_cast<unsigned*>(0x0091601cu) = 0x11223344u;
                *reinterpret_cast<unsigned*>(0x00916018u) = 0x55667788u;
                *reinterpret_cast<unsigned*>(0x00916020u) = 0x99aabbccu;
                *reinterpret_cast<unsigned*>(0x00916024u) = 0xddeeff00u;

                if (side == 0) {
                    nfs::math::AdvanceToggleTimers();
                } else {
                    original();
                }

                unsigned* const into = side == 0 ? oursSnapshot : theirsSnapshot;
                for (unsigned index = 0; index < 7; ++index) {
                    into[index] =
                        *reinterpret_cast<unsigned*>(kGlobals[index]);
                }
            }
            char name[64];
            snprintf(name, sizeof name, "AdvanceToggleTimers[%u]", label++);
            bad += CompareWords(name, oursSnapshot, theirsSnapshot,
                                sizeof oursSnapshot);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00749FB0

int StoreFourPointsAndSpanCase() {
    using Fn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned,
                                 unsigned, unsigned, unsigned, unsigned,
                                 unsigned, unsigned, unsigned, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00749fb0);

    // Слова кладутся словами, и только первые две точки читаются обратно
    // вещественными: сигнальный NaN здесь спрашивает настоящее.
    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        unsigned words[12];
        for (unsigned slot = 0; slot < 12; ++slot) {
            const float value = kValues[(i + slot * 2) % kValueCount];
            memcpy(&words[slot], &value, sizeof value);
        }
        g_wide.Fill(0x3c);
        nfs::math::StoreFourPointsAndSpan(
            g_wide.Ours(), words[0], words[1], words[2], words[3], words[4],
            words[5], words[6], words[7], words[8], words[9], words[10],
            words[11]);
        original(g_wide.Theirs(), words[0], words[1], words[2], words[3],
                 words[4], words[5], words[6], words[7], words[8], words[9],
                 words[10], words[11]);
        char name[64];
        snprintf(name, sizeof name, "StoreFourPointsAndSpan[%u]", label++);
        bad += g_wide.Compare(name);
    }
    // И обычными числами, где корень действительно считается.
    for (unsigned i = 0; i < kPlainCount; ++i) {
        unsigned words[12];
        for (unsigned slot = 0; slot < 12; ++slot) {
            const float value = kPlain[(i + slot * 3) % kPlainCount];
            memcpy(&words[slot], &value, sizeof value);
        }
        g_wide.Fill(0x3c);
        nfs::math::StoreFourPointsAndSpan(
            g_wide.Ours(), words[0], words[1], words[2], words[3], words[4],
            words[5], words[6], words[7], words[8], words[9], words[10],
            words[11]);
        original(g_wide.Theirs(), words[0], words[1], words[2], words[3],
                 words[4], words[5], words[6], words[7], words[8], words[9],
                 words[10], words[11]);
        char name[64];
        snprintf(name, sizeof name, "StoreFourPointsAndSpan[%u]", label++);
        bad += g_wide.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x0048D8E0

int QuaternionFromEulerAnglesCase() {
    using Fn = void(const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0048d8e0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kAngleCount; ++i) {
        for (unsigned j = 0; j < kAngleCount; ++j) {
            ResetAll();
            g_blockA.Seed(kArray + 0, kAngles[i]);
            g_blockA.Seed(kArray + 4, kAngles[j]);
            g_blockA.Seed(kArray + 8, kAngles[(i + j) % kAngleCount]);
            nfs::math::QuaternionFromEulerAngles(Array(g_blockA, true),
                                                 Array(g_blockB, true));
            original(Array(g_blockA, false), Array(g_blockB, false));
            char name[64];
            snprintf(name, sizeof name, "QuaternionFromEulerAngles[%u]",
                     label++);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00493850

int TransformPointByMatrixCase() {
    using Fn = void NFS_THISCALL(const void*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00493850);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kQuietValueCount; ++i) {
        ResetAll();
        SeedQuiet(g_blockA, i, 3);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_object.Seed(kArray + slot * 4,
                          kQuietValues[(i + slot) % kQuietValueCount]);
        }
        nfs::math::TransformPointByMatrix(Base(g_object, true),
                                          Array(g_blockA, true),
                                          Array(g_blockB, true));
        original(Base(g_object, false), Array(g_blockA, false),
                 Array(g_blockB, false));
        char name[64];
        snprintf(name, sizeof name, "TransformPointByMatrix[%u]", label++);
        bad += g_blockB.Compare(name);
    }
    // На месте: та самая ветка, ради которой первая компонента буферится.
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        SeedPlain(g_blockA, i, 3);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_object.Seed(kArray + slot * 4, kPlain[(i + slot) % kPlainCount]);
        }
        nfs::math::TransformPointByMatrix(Base(g_object, true),
                                          Array(g_blockA, true),
                                          Array(g_blockA, true));
        original(Base(g_object, false), Array(g_blockA, false),
                 Array(g_blockA, false));
        char name[64];
        snprintf(name, sizeof name, "TransformPointByMatrix[на месте %u]",
                 label++);
        bad += g_blockA.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C69E0

int TransformPointThroughMatrixCase() {
    using Fn = void(const float*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c69e0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kQuietValueCount; ++i) {
        ResetAll();
        SeedQuiet(g_blockA, i, 3);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_object.Seed(kArray + slot * 4,
                          kQuietValues[(i + slot) % kQuietValueCount]);
        }
        nfs::math::TransformPointThroughMatrix(Array(g_blockA, true),
                                               Base(g_object, true),
                                               Array(g_blockB, true));
        original(Array(g_blockA, false), Base(g_object, false),
                 Array(g_blockB, false));
        char name[64];
        snprintf(name, sizeof name, "TransformPointThroughMatrix[%u]", label++);
        bad += g_blockB.Compare(name);
    }
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        SeedPlain(g_blockA, i, 3);
        for (unsigned slot = 0; slot < 16; ++slot) {
            g_object.Seed(kArray + slot * 4, kPlain[(i + slot) % kPlainCount]);
        }
        nfs::math::TransformPointThroughMatrix(Array(g_blockA, true),
                                               Base(g_object, true),
                                               Array(g_blockA, true));
        original(Array(g_blockA, false), Base(g_object, false),
                 Array(g_blockA, false));
        char name[64];
        snprintf(name, sizeof name, "TransformPointThroughMatrix[на месте %u]",
                 label++);
        bad += g_blockA.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x005AD0F0

int PublishQuaternionProductCase() {
    using Fn = float* NFS_THISCALL(const void*, float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005ad0f0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kQuietValueCount; ++i) {
        ResetAll();
        for (unsigned slot = 0; slot < 4; ++slot) {
            g_object.Seed(slot * 4,
                          kQuietValues[(i + slot * 3) % kQuietValueCount]);
        }
        SeedQuiet(g_blockA, i + 2, 4);
        float* const ours = nfs::math::PublishQuaternionProduct(
            g_object.Ours(), Array(g_blockB, true), Array(g_blockA, true));
        float* const theirs = original(g_object.Theirs(),
                                       Array(g_blockB, false),
                                       Array(g_blockA, false));
        char name[64];
        snprintf(name, sizeof name, "PublishQuaternionProduct[%u]", label);
        // Ответ — сам приёмник; сверяется, что каждая сторона вернула свой.
        const int oursRight = ours == Array(g_blockB, true) ? 1 : 0;
        const int theirsRight = theirs == Array(g_blockB, false) ? 1 : 0;
        bad += CompareInt("PublishQuaternionProduct[адрес]", label++, oursRight,
                          theirsRight);
        bad += g_blockB.Compare(name);
    }
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        for (unsigned slot = 0; slot < 4; ++slot) {
            g_object.Seed(slot * 4, kPlain[(i + slot * 3) % kPlainCount]);
        }
        SeedPlain(g_blockA, i + 2, 4);
        nfs::math::PublishQuaternionProduct(
            g_object.Ours(), Array(g_blockB, true), Array(g_blockA, true));
        original(g_object.Theirs(), Array(g_blockB, false),
                 Array(g_blockA, false));
        char name[64];
        snprintf(name, sizeof name, "PublishQuaternionProduct[%u]", label++);
        bad += g_blockB.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C9D90

int SquaredDistanceToSegmentXZCase() {
    using Fn = float(const float*, const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c9d90);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kQuietValueCount; ++i) {
        ResetAll();
        SeedQuiet(g_object, i, 3);
        SeedQuiet(g_blockA, i + 3, 3);
        SeedQuiet(g_blockB, i + 7, 3);
        const float ours = nfs::math::SquaredDistanceToSegmentXZ(
            Array(g_object, true), Array(g_blockA, true),
            Array(g_blockB, true));
        const long double theirs = original(Array(g_object, false),
                                      Array(g_blockA, false),
                                      Array(g_blockB, false));
        bad += CompareOne("SquaredDistanceToSegmentXZ", label++, ours, theirs);
    }
    // Обычные числа: только на них позиция садится по обе стороны от нуля и
    // единицы, и все три ветки зажима действительно проходятся.
    const float alongs[] = {-2.0f, -1.0f, -0.5f, 0.0f, 0.25f, 0.5f,
                            1.0f,  1.5f,  3.0f,  1e-8f, 1e8f};
    for (unsigned a = 0; a < sizeof(alongs) / sizeof(alongs[0]); ++a) {
        for (unsigned i = 0; i < kPlainCount; ++i) {
            ResetAll();
            g_object.Seed(kArray + 0, alongs[a]);
            g_object.Seed(kArray + 4, kPlain[i]);
            g_object.Seed(kArray + 8, kPlain[(i + 5) % kPlainCount]);
            g_blockA.Seed(kArray + 0, 0.0f);
            g_blockA.Seed(kArray + 4, 0.0f);
            g_blockA.Seed(kArray + 8, 0.0f);
            g_blockB.Seed(kArray + 0, 1.0f);
            g_blockB.Seed(kArray + 4, 0.0f);
            g_blockB.Seed(kArray + 8, kPlain[(i + 2) % kPlainCount]);
            const float ours = nfs::math::SquaredDistanceToSegmentXZ(
                Array(g_object, true), Array(g_blockA, true),
                Array(g_blockB, true));
            const long double theirs = original(Array(g_object, false),
                                          Array(g_blockA, false),
                                          Array(g_blockB, false));
            bad += CompareOne("SquaredDistanceToSegmentXZ", label++, ours,
                              theirs);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005CB510

int MakeTurnMatrixFromThreeCase() {
    using Fn = void(const float*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005cb510);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kAngleCount; ++i) {
        for (unsigned j = 0; j < kAngleCount; ++j) {
            ResetAll();
            g_blockA.Seed(kArray + 0, kAngles[i]);
            g_blockA.Seed(kArray + 4, kAngles[j]);
            g_blockA.Seed(kArray + 8, kAngles[(i + j + 1) % kAngleCount]);
            nfs::math::MakeTurnMatrixFromThree(Array(g_blockA, true),
                                               Base(g_object, true));
            original(Array(g_blockA, false), Base(g_object, false));
            char name[64];
            snprintf(name, sizeof name, "MakeTurnMatrixFromThree[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045FF40

int LargestGapEitherSideCase() {
    // Ответ снимается во всю ширину: у 0x0045FF40 он широк на том пути, где
    // первая разность выигрывает у всех пяти остальных, и узок на прочих.
    using Fn = long double(const float*, const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045ff40);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        for (unsigned slot = 0; slot < 3; ++slot) {
            g_object.Seed(kArray + slot * 4,
                          kValues[(i + slot) % kValueCount]);
            g_blockA.Seed(kArray + slot * 4,
                          kValues[(i + slot * 4) % kValueCount]);
            g_blockB.Seed(kArray + slot * 4,
                          kValues[(i + slot * 7) % kValueCount]);
        }
        const long double ours = nfs::math::LargestGapEitherSide(
            Array(g_object, true), Array(g_blockA, true),
            Array(g_blockB, true));
        const long double theirs = original(Array(g_object, false),
                                      Array(g_blockA, false),
                                      Array(g_blockB, false));
        bad += CompareWideOne("LargestGapEitherSide", label++, ours, theirs);
    }
    // Обычные числа: там, где ничьи между разностями действительно бывают, и
    // «не больше» отличается от «меньше».
    const float ties[] = {0.0f, 1.0f, 2.0f, -1.0f, 0.5f};
    for (unsigned a = 0; a < sizeof(ties) / sizeof(ties[0]); ++a) {
        for (unsigned b = 0; b < sizeof(ties) / sizeof(ties[0]); ++b) {
            ResetAll();
            for (unsigned slot = 0; slot < 3; ++slot) {
                g_object.Seed(kArray + slot * 4, ties[a]);
                g_blockA.Seed(kArray + slot * 4, ties[b]);
                g_blockB.Seed(kArray + slot * 4, ties[(a + b) % 5]);
            }
            const long double ours = nfs::math::LargestGapEitherSide(
                Array(g_object, true), Array(g_blockA, true),
                Array(g_blockB, true));
            const long double theirs = original(Array(g_object, false),
                                          Array(g_blockA, false),
                                          Array(g_blockB, false));
            bad += CompareWideOne("LargestGapEitherSide", label++, ours, theirs);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004e1350, "SampleIntegerRampBetween",
              SampleIntegerRampBetweenCase);
NFS_DIFF_CASE(0x004fa510, "TransformFourVector", TransformFourVectorCase);
NFS_DIFF_CASE(0x005c68e0, "AccumulateFourthTimesVector",
              AccumulateFourthTimesVectorCase);
NFS_DIFF_CASE(0x004fc800, "AdvanceToggleTimers", AdvanceToggleTimersCase);
NFS_DIFF_CASE(0x00749fb0, "StoreFourPointsAndSpan",
              StoreFourPointsAndSpanCase);
NFS_DIFF_CASE(0x0048d8e0, "QuaternionFromEulerAngles",
              QuaternionFromEulerAnglesCase);
NFS_DIFF_CASE(0x00493850, "TransformPointByMatrix",
              TransformPointByMatrixCase);
NFS_DIFF_CASE(0x005c69e0, "TransformPointThroughMatrix",
              TransformPointThroughMatrixCase);
NFS_DIFF_CASE(0x005ad0f0, "PublishQuaternionProduct",
              PublishQuaternionProductCase);
NFS_DIFF_CASE(0x005c9d90, "SquaredDistanceToSegmentXZ",
              SquaredDistanceToSegmentXZCase);
NFS_DIFF_CASE(0x005cb510, "MakeTurnMatrixFromThree",
              MakeTurnMatrixFromThreeCase);
NFS_DIFF_CASE(0x0045ff40, "LargestGapEitherSide", LargestGapEitherSideCase);
