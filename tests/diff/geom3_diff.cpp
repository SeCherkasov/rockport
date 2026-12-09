#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom3.cpp — пятнадцати подмен полосы: аффинные
// преобразования, ряд косинуса, две нормализации и две ближайшие точки.
//
// Ни одна из пятнадцати не зовёт наружу, поэтому стенду отдаётся вся полоса.
// Просится она сюда по двум причинам.
//
// Первая — `CosineOfAngle` (`0x00824349`): это не косинус библиотеки, а ряд
// двенадцатого порядка с приведением, которое только вычитает. Сверить его
// с оригиналом можно лишь на одних данных: он верен ровно там, где верен
// оригинал, и расходиться с ним обязан одинаково.
//
// Вторая — округление. Две ближайшие точки (`0x00767640` и `0x007675c0`)
// кладут в слот **одну** из двух разностей и дальше пользуются ей то
// округлённой, то широкой: длина считается от широкой, числитель и ответ — от
// округлённой, а вторая разность остаётся широкой везде. Прочитать такую
// несимметрию по дизассемблеру можно, а заметить её пропуск — только здесь.
//
// Приведение угла в `CosineOfAngle` вычитает по кругу, поэтому бесконечность
// и очень большие углы на вход не идут: у обеих сторон это вечный цикл.

namespace nfs::math {

void TransformPoint(const float* point, const void* matrix, float* result);
void UntranslateAndRotate(const float* point, const void* matrix,
                          float* result);
void MergeRangeWithPoint2D(float* low, float* high, const float* point);
void ScaleAndAccumulate(int count, float scale, const float* source,
                        float* destination);
float CosineOfAngle(float angle);
int PointInsideGrownBox(const float* low, const float* high,
                        const float* point, float margin);
void InvertRigidTransformInPlace(void* matrix);
void NFS_THISCALL FillTenFieldRecord(void* self, unsigned first,
                                     unsigned second, unsigned third,
                                     unsigned fourth, const float* firstRow,
                                     const float* secondRow,
                                     const float* thirdRow, unsigned eighth,
                                     unsigned ninth, unsigned tenth);
bool NFS_THISCALL SegmentInsideSphere(const void* self, const float* ends);
void NormaliseThree(float* result, const float* source);
void NormaliseThreeScaled(float* result, const float* source, float scale);
void ClosestPointOnLineXZ(const float* point, const float* origin,
                          const float* target, float* result);
void ClosestPointOnSegmentXZ(const float* point, const void* segment,
                             float* result);
bool NFS_THISCALL PairHasReachedEnds(const void* self);
long double LargestOverhang2D(const float* first, const float* second,
                        const float* point);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::CompareOne;
using ::nfs::diff::CompareWideOne;
using ::nfs::diff::Constant;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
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

// Массивы лежат в середине блока: ошибка на единицу в любую сторону видна
// только по байтам вокруг них. `ScaleAndAccumulate` при нулевом счёте пишет
// **до** приёмника — оригинал так и делает, — и запас перед массивом нужен
// в том числе для этого.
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

// ---------------------------------------------------------- 0x00486610

int TransformPointCase() {
    using Fn = void(const float*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00486610);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            ResetAll();
            for (unsigned slot = 0; slot < 16; ++slot) {
                g_blockA.Seed(slot * 4,
                              pass == 0
                                  ? kQuietValues[(i + slot) % kQuietValueCount]
                                  : kPlain[(i + slot) % kPlainCount]);
            }
            if (pass == 0) {
                SeedQuiet(g_blockB, i, 3);
            } else {
                SeedPlain(g_blockB, i, 3);
            }

            nfs::math::TransformPoint(Array(g_blockB, true), g_blockA.Ours(),
                                      Array(g_blockC, true));
            original(Array(g_blockB, false), g_blockA.Theirs(),
                     Array(g_blockC, false));

            char name[64];
            snprintf(name, sizeof name, "TransformPoint[%u]", label++);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005CABD0

int UntranslateAndRotateCase() {
    using Fn = void(const float*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005cabd0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            ResetAll();
            for (unsigned slot = 0; slot < 16; ++slot) {
                g_blockA.Seed(slot * 4,
                              pass == 0
                                  ? kQuietValues[(i + slot) % kQuietValueCount]
                                  : kPlain[(i + slot) % kPlainCount]);
            }
            if (pass == 0) {
                SeedQuiet(g_blockB, i, 3);
            } else {
                SeedPlain(g_blockB, i, 3);
            }

            nfs::math::UntranslateAndRotate(Array(g_blockB, true),
                                            g_blockA.Ours(),
                                            Array(g_blockC, true));
            original(Array(g_blockB, false), g_blockA.Theirs(),
                     Array(g_blockC, false));

            char name[64];
            snprintf(name, sizeof name, "UntranslateAndRotate[%u]", label++);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045F850

int MergeRangeWithPoint2DCase() {
    using Fn = void(float*, float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f850);

    int bad = 0;
    unsigned label = 0;
    // Врозь и на месте: оригинал вычитывает обе стороны до первой записи, и
    // проверить это можно только вызовом с общим указателем.
    for (unsigned place = 0; place < 3; ++place) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                ResetAll();
                SeedVector(g_blockA, i, 2);
                SeedVector(g_blockB, i + j * 2, 2);
                SeedVector(g_blockC, i + j * 5, 2);

                float* const oursLow = Array(g_blockA, true);
                float* const theirsLow = Array(g_blockA, false);
                float* const oursHigh =
                    place == 1 ? oursLow : Array(g_blockB, true);
                float* const theirsHigh =
                    place == 1 ? theirsLow : Array(g_blockB, false);
                const float* const oursPoint =
                    place == 2 ? oursLow : Array(g_blockC, true);
                const float* const theirsPoint =
                    place == 2 ? theirsLow : Array(g_blockC, false);

                nfs::math::MergeRangeWithPoint2D(oursLow, oursHigh, oursPoint);
                original(theirsLow, theirsHigh, theirsPoint);

                char name[64];
                snprintf(name, sizeof name, "MergeRangeWithPoint2D[%u]",
                         label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x008251F0

int ScaleAndAccumulateCase() {
    using Fn = void(int, float, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x008251f0);

    // Ноль включён нарочно: оригинал прогоняет на нём один круг развёрнутого
    // тела по четырём словам **перед** массивом, и повторять надо это же.
    const int counts[] = {0, 1, 2, 3, 4, 5, 7, 8, 9, 12};
    const float scales[] = {0.0f, kNegZero, 1.0f, -1.0f, 0.5f, kNaN, kInf};

    int bad = 0;
    unsigned label = 0;
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        for (unsigned s = 0; s < sizeof(scales) / sizeof(scales[0]); ++s) {
            for (unsigned i = 0; i < 4; ++i) {
                ResetAll();
                for (unsigned slot = 0; slot < 16; ++slot) {
                    g_blockA.Seed(kArray + slot * 4,
                                  kPlain[(i + slot) % kPlainCount]);
                    g_blockB.Seed(kArray + slot * 4,
                                  kPlain[(i + slot * 3) % kPlainCount]);
                }

                nfs::math::ScaleAndAccumulate(counts[c], scales[s],
                                              Array(g_blockA, true),
                                              Array(g_blockB, true));
                original(counts[c], scales[s], Array(g_blockA, false),
                         Array(g_blockB, false));

                char name[64];
                snprintf(name, sizeof name, "ScaleAndAccumulate[%u]", label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00824349

int CosineOfAngleCase() {
    using Fn = float(float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00824349);

    // Приведение только вычитает и вычитает по кругу, поэтому бесконечность
    // и большие углы — вечный цикл у обеих сторон. Берётся то, что берут
    // вызывающие: несколько кругов в обе стороны и границы приведения.
    const float angles[] = {
        0.0f,      kNegZero,   1.0f,      -1.0f,      3.14159265f,
        -3.14159265f, 6.2831853f, 6.2831855f, 6.2831851f, 12.566371f,
        62.831852f, -62.831852f, 0.5f,      -0.5f,      1e-20f,
        kNaN,
    };

    int bad = 0;
    for (unsigned a = 0; a < sizeof(angles) / sizeof(angles[0]); ++a) {
        const float ours = nfs::math::CosineOfAngle(angles[a]);
        const float theirs = original(angles[a]);
        bad += CompareOne("CosineOfAngle", a, ours, theirs);
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045FDE0

int PointInsideGrownBoxCase() {
    // The whole eax, not al: the original answers `mov eax,1` / `xor
    // eax,eax` and its callers test eax (0x0074E68C).
    using Fn = int(const float*, const float*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045fde0);

    const float margins[] = {0.0f, kNegZero, 1.0f, -1.0f, kInf, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned m = 0; m < sizeof(margins) / sizeof(margins[0]); ++m) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                ResetAll();
                SeedVector(g_blockA, i, 3);
                SeedVector(g_blockB, i + j, 3);
                SeedVector(g_blockC, i + j * 4, 3);

                const int ours = nfs::math::PointInsideGrownBox(
                    Array(g_blockA, true), Array(g_blockB, true),
                    Array(g_blockC, true), margins[m]);
                const int theirs = original(
                    Array(g_blockA, false), Array(g_blockB, false),
                    Array(g_blockC, false), margins[m]);
                char name[64];
                snprintf(name, sizeof name, "PointInsideGrownBox[%u]",
                         label++);
                bad += ::nfs::diff::CompareWords(name, &ours, &theirs, 4);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C8CC0

int InvertRigidTransformInPlaceCase() {
    using Fn = void(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c8cc0);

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

            nfs::math::InvertRigidTransformInPlace(g_object.Ours());
            original(g_object.Theirs());

            char name[64];
            snprintf(name, sizeof name, "InvertRigidTransformInPlace[%u]",
                     label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00736F60

int FillTenFieldRecordCase() {
    using Fn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned,
                                 const float*, const float*, const float*,
                                 unsigned, unsigned, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00736f60);

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        SeedVector(g_blockA, i, 3);
        SeedVector(g_blockB, i + 2, 3);
        SeedVector(g_blockC, i + 5, 3);

        const unsigned base = 0x11110000u + i * 0x101u;
        nfs::math::FillTenFieldRecord(
            g_object.Ours(), base, base + 1, base + 2, base + 3,
            Array(g_blockA, true), Array(g_blockB, true),
            Array(g_blockC, true), base + 7, base + 8, base + 9);
        original(g_object.Theirs(), base, base + 1, base + 2, base + 3,
                 Array(g_blockA, false), Array(g_blockB, false),
                 Array(g_blockC, false), base + 7, base + 8, base + 9);

        char name[64];
        snprintf(name, sizeof name, "FillTenFieldRecord[%u]", i);
        bad += g_object.Compare(name);
        bad += g_blockA.Compare(name);
        bad += g_blockB.Compare(name);
        bad += g_blockC.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00762F80

int SegmentInsideSphereCase() {
    using Fn = bool NFS_THISCALL(const void*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00762f80);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                ResetAll();
                for (unsigned slot = 0; slot < 4; ++slot) {
                    g_object.Seed(0x20 + slot * 4,
                                  pass == 0
                                      ? kValues[(i + slot) % kValueCount]
                                      : kPlain[(i + slot) % kPlainCount]);
                }
                // Два конца по четыре слова: второй начинается на `+0x10`.
                for (unsigned slot = 0; slot < 8; ++slot) {
                    g_blockA.Seed(kArray + slot * 4,
                                  pass == 0
                                      ? kValues[(i + j + slot) % kValueCount]
                                      : kPlain[(i + j + slot) % kPlainCount]);
                }

                const bool ours = nfs::math::SegmentInsideSphere(
                    g_object.Ours(), Array(g_blockA, true));
                const bool theirs =
                    original(g_object.Theirs(), Array(g_blockA, false));
                bad += CompareBool("SegmentInsideSphere", label++, ours,
                                   theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045F490

int NormaliseThreeCase() {
    using Fn = void(float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f490);

    int bad = 0;
    unsigned label = 0;
    for (unsigned place = 0; place < 2; ++place) {
        for (unsigned pass = 0; pass < 2; ++pass) {
            for (unsigned i = 0; i < kValueCount; ++i) {
                ResetAll();
                if (pass == 0) {
                    SeedVector(g_blockA, i, 3);
                } else {
                    SeedPlain(g_blockA, i, 3);
                }

                float* const oursSource = Array(g_blockA, true);
                const float* const theirsSource = Array(g_blockA, false);
                float* const oursResult =
                    place == 0 ? Array(g_blockB, true) : oursSource;
                float* const theirsResult =
                    place == 0 ? Array(g_blockB, false)
                               : const_cast<float*>(theirsSource);

                nfs::math::NormaliseThree(oursResult, oursSource);
                original(theirsResult, theirsSource);

                char name[64];
                snprintf(name, sizeof name, "NormaliseThree[%u]", label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045F510

int NormaliseThreeScaledCase() {
    using Fn = void(float*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f510);

    const float scales[] = {0.0f, kNegZero, 1.0f, -1.0f, 2.0f, 0.5f, kInf,
                            kNaN, 1e-30f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof(scales) / sizeof(scales[0]); ++s) {
        for (unsigned pass = 0; pass < 2; ++pass) {
            for (unsigned i = 0; i < kValueCount; ++i) {
                ResetAll();
                if (pass == 0) {
                    SeedVector(g_blockA, i, 3);
                } else {
                    SeedPlain(g_blockA, i, 3);
                }

                nfs::math::NormaliseThreeScaled(Array(g_blockB, true),
                                                Array(g_blockA, true),
                                                scales[s]);
                original(Array(g_blockB, false), Array(g_blockA, false),
                         scales[s]);

                char name[64];
                snprintf(name, sizeof name, "NormaliseThreeScaled[%u]",
                         label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00767640

int ClosestPointOnLineXZCase() {
    using Fn = void(const float*, const float*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00767640);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                ResetAll();
                if (pass == 0) {
                    SeedVector(g_blockA, i, 3);
                    SeedVector(g_blockB, i + j, 3);
                    SeedVector(g_blockC, i + j * 3, 3);
                } else {
                    SeedPlain(g_blockA, i, 3);
                    SeedPlain(g_blockB, i + j, 3);
                    SeedPlain(g_blockC, i + j * 3, 3);
                }

                nfs::math::ClosestPointOnLineXZ(
                    Array(g_blockA, true), Array(g_blockB, true),
                    Array(g_blockC, true), Array(g_object, true));
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockC, false), Array(g_object, false));

                char name[64];
                snprintf(name, sizeof name, "ClosestPointOnLineXZ[%u]",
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

// ---------------------------------------------------------- 0x007675C0

int ClosestPointOnSegmentXZCase() {
    using Fn = void(const float*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007675c0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                ResetAll();
                // Оба конца в одном объекте, шестнадцать байт врозь.
                for (unsigned slot = 0; slot < 8; ++slot) {
                    g_blockB.Seed(kArray + slot * 4,
                                  pass == 0
                                      ? kValues[(i + j + slot) % kValueCount]
                                      : kPlain[(i + j + slot) % kPlainCount]);
                }
                if (pass == 0) {
                    SeedVector(g_blockA, i, 3);
                } else {
                    SeedPlain(g_blockA, i, 3);
                }

                nfs::math::ClosestPointOnSegmentXZ(Array(g_blockA, true),
                                                   Array(g_blockB, true),
                                                   Array(g_object, true));
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_object, false));

                char name[64];
                snprintf(name, sizeof name, "ClosestPointOnSegmentXZ[%u]",
                         label++);
                bad += g_object.Compare(name);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00626F70

int PairHasReachedEndsCase() {
    using Fn = bool NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00626f70);

    const float points[] = {0.0f, kNegZero,   1.0f, 0.5f,  0.4999999f,
                            0.5000001f, -1.0f, kNaN, kInf, 0.25f};

    int bad = 0;
    unsigned label = 0;
    for (int mode = 0; mode < 4; ++mode) {
        for (unsigned a = 0; a < sizeof(points) / sizeof(points[0]); ++a) {
            for (unsigned b = 0; b < sizeof(points) / sizeof(points[0]); ++b) {
                ResetAll();
                g_object.SeedWord(0x00, static_cast<unsigned>(mode));
                g_object.SeedPointer(0x08, g_blockA, kArray);
                g_object.SeedPointer(0x0c, g_blockB, kArray);
                g_blockA.Seed(kArray, points[a]);
                g_blockB.Seed(kArray, points[b]);

                const bool ours =
                    nfs::math::PairHasReachedEnds(g_object.Ours());
                const bool theirs = original(g_object.Theirs());
                bad += CompareBool("PairHasReachedEnds", label++, ours,
                                   theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045FAF0

int LargestOverhang2DCase() {
    // Ответ снимается во всю ширину: первая нависающая разность остаётся у
    // 0x0045FAF0 на регистровом стеке (`fsub` на 0x0045FB05), а три остальные
    // проходят через четырёхбайтовый слот. Узкое сравнение округлило бы нашу
    // сторону само и погасило бы ровно то различие, ради которого спрашивают.
    using Fn = long double(const float*, const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045faf0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < 5; ++j) {
            ResetAll();
            SeedVector(g_blockA, i, 2);
            SeedVector(g_blockB, i + j, 2);
            SeedVector(g_blockC, i + j * 4, 2);

            const long double ours = nfs::math::LargestOverhang2D(
                Array(g_blockA, true), Array(g_blockB, true),
                Array(g_blockC, true));
            const long double theirs =
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockC, false));
            bad += CompareWideOne("LargestOverhang2D", label++, ours, theirs);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00486610, "TransformPoint", TransformPointCase);
NFS_DIFF_CASE(0x005cabd0, "UntranslateAndRotate", UntranslateAndRotateCase);
NFS_DIFF_CASE(0x0045f850, "MergeRangeWithPoint2D", MergeRangeWithPoint2DCase);
NFS_DIFF_CASE(0x008251f0, "ScaleAndAccumulate", ScaleAndAccumulateCase);
NFS_DIFF_CASE(0x00824349, "CosineOfAngle", CosineOfAngleCase);
NFS_DIFF_CASE(0x0045fde0, "PointInsideGrownBox", PointInsideGrownBoxCase);
NFS_DIFF_CASE(0x005c8cc0, "InvertRigidTransformInPlace",
              InvertRigidTransformInPlaceCase);
NFS_DIFF_CASE(0x00736f60, "FillTenFieldRecord", FillTenFieldRecordCase);
NFS_DIFF_CASE(0x00762f80, "SegmentInsideSphere", SegmentInsideSphereCase);
NFS_DIFF_CASE(0x0045f490, "NormaliseThree", NormaliseThreeCase);
NFS_DIFF_CASE(0x0045f510, "NormaliseThreeScaled", NormaliseThreeScaledCase);
NFS_DIFF_CASE(0x00767640, "ClosestPointOnLineXZ", ClosestPointOnLineXZCase);
NFS_DIFF_CASE(0x007675c0, "ClosestPointOnSegmentXZ",
              ClosestPointOnSegmentXZCase);
NFS_DIFF_CASE(0x00626f70, "PairHasReachedEnds", PairHasReachedEndsCase);
NFS_DIFF_CASE(0x0045faf0, "LargestOverhang2D", LargestOverhang2DCase);
