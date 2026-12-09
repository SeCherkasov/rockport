#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom6.cpp — шестнадцати подмен хвоста полосы
// 91-160 байт: распаковка байтов и коротких слов, аффинные преобразования,
// углы, зажимы и два сравнения.
//
// Полоса замечательна тем, что ни одна из шестнадцати не зовёт наружу вовсе:
// вызовов внутрь тела у них от нуля до двадцати трёх, наружу — ноль у всех.
// Стенду это отдаётся целиком, вместе с тремя глобалями, которые они читают
// (`0x00988e84`, `0x00925b14`, `0x0091cf90`) — эти сеются здесь же.
//
// Три места в полосе оригинал округляет до float посреди выражения (`fst`
// без снятия), и два из трёх при чтении оказались мёртвыми: по `0x00767a4c`
// приёмник `[esp+0x8]` не читается ни разу, а по `0x007681bb` округляется
// значение, которое и так пришло из поля float. Живое одно — `0x005dc1bc`:
// произведение короткого слова на константу кладётся в слот и оттуда же
// перечитывается под второе сравнение и под запись. Разбор обязан пройти по
// границам зажима, чтобы вопрос «широкое или округлённое» вообще был задан.

namespace nfs::math {

void NFS_THISCALL UnpackBytesThroughBlock(const void* self, const void* block,
                                          float* result);
float NFS_STDCALL ShapeAxisIntoRange(int reading, int bend, int low, int high);
void NFS_THISCALL OpenSpanRecord(void* self, const float* point);
void ApplyTransformToPoint(float* result, const void* matrix,
                           const float* point);
void NFS_THISCALL ArmDefaultTimedEvent(void* self, float duration);
float ProjectionFractionOnSegment(const float* point, const void* segment);
void NormalisePlanar(float* result, const float* source);
void NFS_THISCALL PublishSlopeIfSteep(void* self, float limit);
float AngleBetweenVectors(const float* first, const float* second);
void NFS_THISCALL MapPointIntoViewport(void* self, float* point);
void RotateThroughSquareMatrix(int count, const float* source,
                               const void* matrix, float* result);
bool NFS_THISCALL PairHasReachedStarts(const void* self);
int FourComponentsWithinTolerance(const float* first, const float* second,
                                  float tolerance);
void NFS_THISCALL PublishClampedStickAxis(void* self);
bool NFS_THISCALL PointInsideSixPlanes(const void* self, const void* sphere);
int CompareByFirstThenSecond(const float* const* first,
                             const float* const* second);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::CompareInt;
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

// Ось стика пишет по `+0x449c`, поэтому объект под неё отдельный и большой:
// заводить таким весь набор незачем.
Twin<0x4500> g_stick;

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
// только по байтам вокруг них.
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

// То же из набора без сигнального NaN — для тех двух разборов, где не-числа
// перемножаются между собой; почему, написано в `twin.h`. Здесь у этого есть
// и прямое подтверждение байтами: правило x87 для пары «тихий и сигнальный»
// возвращает **исходный** тихий операнд, то есть ответ зависит от того, какой
// из двух стои́т приёмником, а какой источником. У оригинала это
// `fld [eax+0x10]; fmul [ecx+0x4]`, у нас GCC собрал `fmuls 0x10(%eax)` при
// точке в `st(0)` — операнды переставлены. Переставлены они не по нашему
// исходнику: там написано `At<float>(matrix, 0x20) * point[2]`, а собрано
// `p[2] * m[0x20]`. Закрепить порядок из C++ нечем.
template <unsigned Size>
void SeedQuiet(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4,
                   kQuietValues[(base + index * 3) % kQuietValueCount]);
    }
}

// Обычные числа без особых значений: там, где считается длина или частное,
// один NaN на входе делает ответом NaN всё, и ветка ниже не проверяется.
const float kPlain[] = {0.0f,  1.0f,   -1.0f,  0.5f,  -0.25f,
                        3.0f,  -7.5f,  100.0f, 1e-8f, 1e8f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

template <unsigned Size>
void SeedPlain(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4, kPlain[(base + index * 3) % kPlainCount]);
    }
}

// ---------------------------------------------------------- 0x004949A0

int UnpackBytesThroughBlockCase() {
    using Fn = void NFS_THISCALL(const void*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004949a0);

    const unsigned char bytes[] = {0x00, 0x01, 0x02, 0x7f, 0x80, 0xfe, 0xff};
    int bad = 0;
    unsigned label = 0;
    for (unsigned b = 0; b < sizeof(bytes) / sizeof(bytes[0]); ++b) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_object.SeedByte(0x00, bytes[b]);
            g_object.SeedByte(0x01, bytes[(b + 3) % sizeof(bytes)]);
            g_object.SeedByte(0x02, bytes[(b + 5) % sizeof(bytes)]);
            for (unsigned slot = 0; slot < 6; ++slot) {
                g_blockA.Seed(slot * 4, kValues[(i + slot * 2) % kValueCount]);
            }

            nfs::math::UnpackBytesThroughBlock(g_object.Ours(), g_blockA.Ours(),
                                               Array(g_blockB, true));
            original(g_object.Theirs(), g_blockA.Theirs(),
                     Array(g_blockB, false));

            char name[64];
            snprintf(name, sizeof name, "UnpackBytesThroughBlock[%u]",
                     label++);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006C9F20

int ShapeAxisIntoRangeCase() {
    using Fn = float NFS_STDCALL(int, int, int, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c9f20);

    // Ноль изгиба оставляет отклик прямым, сотня — кубическим; отрицательный
    // и больший сотни оригинал не отсекает, и это тоже надо пройти.
    const int bends[] = {-100, 0, 25, 50, 100, 250};
    // Показание идёт от нуля до тысячи с лишним: центр полосы на 511.
    const int readings[] = {0, 1, 255, 510, 511, 512, 1022, 1023, -1};
    // Концы полосы, в том числе перевёрнутые и нечётные — половина от них
    // берётся целочисленным делением, а оно у отрицательных к нулю.
    const int lows[] = {0, 1, -1, -7, 100};
    const int highs[] = {0, 2, 255, -8, 101};

    int bad = 0;
    unsigned label = 0;
    for (unsigned r = 0; r < sizeof(readings) / sizeof(readings[0]); ++r) {
        for (unsigned b = 0; b < sizeof(bends) / sizeof(bends[0]); ++b) {
            for (unsigned e = 0; e < sizeof(lows) / sizeof(lows[0]); ++e) {
                const float ours = nfs::math::ShapeAxisIntoRange(
                    readings[r], bends[b], lows[e], highs[e]);
                const float theirs =
                    original(readings[r], bends[b], lows[e], highs[e]);
                bad += CompareOne("ShapeAxisIntoRange", label++, ours, theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x007681A0

int OpenSpanRecordCase() {
    using Fn = void NFS_THISCALL(void*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007681a0);

    if (!MakeWritable(0x00988e84u, 0x40u)) {
        return 1;
    }

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned flags = 0; flags < 3; ++flags) {
            ResetAll();
            SeedVector(g_blockA, i, 3);
            // Поле `+0x30` оригинал не пишет, а доставляет единицу к тому,
            // что там лежало: ноль, единица и всё разом — три разных исхода.
            const unsigned kept[] = {0u, 1u, 0xfffffffeu};
            g_object.SeedWord(0x30, kept[flags]);
            // Глобаль в игре одна на обе стороны — она не объект, а мир.
            *reinterpret_cast<unsigned*>(0x00988e84u) =
                0xdeadbe00u + i * 7 + flags;

            nfs::math::OpenSpanRecord(g_object.Ours(), Array(g_blockA, true));
            original(g_object.Theirs(), Array(g_blockA, false));

            char name[64];
            snprintf(name, sizeof name, "OpenSpanRecord[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005B0080

int ApplyTransformToPointCase() {
    using Fn = void(float*, const void*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005b0080);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            ResetAll();
            for (unsigned slot = 0; slot < 16; ++slot) {
                const float value =
                    pass == 0 ? kQuietValues[(i + slot) % kQuietValueCount]
                              : kPlain[(i + slot) % kPlainCount];
                g_blockA.Seed(slot * 4, value);
            }
            if (pass == 0) {
                SeedQuiet(g_blockB, i, 3);
            } else {
                SeedPlain(g_blockB, i, 3);
            }

            nfs::math::ApplyTransformToPoint(Array(g_blockC, true),
                                             g_blockA.Ours(),
                                             Array(g_blockB, true));
            original(Array(g_blockC, false), g_blockA.Theirs(),
                     Array(g_blockB, false));

            char name[64];
            snprintf(name, sizeof name, "ApplyTransformToPoint[%u]", label++);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0073DEF0

int ArmDefaultTimedEventCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073def0);

    if (!MakeWritable(0x00925b14u, 0x40u)) {
        return 1;
    }

    // Ноль у длительности уводит за полем владельца, всё прочее берётся как
    // есть; ноль у владельца — единственный выход без записи вовсе.
    const float durations[] = {0.0f, kNegZero, 1.0f, -1.0f, kNaN, kInf};
    const float owned[] = {0.0f, kNegZero, 2.5f, kNaN, kNegInf};

    int bad = 0;
    unsigned label = 0;
    for (unsigned d = 0; d < sizeof(durations) / sizeof(durations[0]); ++d) {
        for (unsigned o = 0; o < sizeof(owned) / sizeof(owned[0]); ++o) {
            ResetAll();
            g_object.SeedPointer(0x1cc, g_blockA);
            g_blockA.SeedPointer(0x00, g_blockB);
            g_blockB.SeedPointer(0x08, g_blockC);
            g_blockC.Seed(0x44, owned[o]);
            *reinterpret_cast<int*>(0x00925b14u) =
                static_cast<int>(d) * 1000 + static_cast<int>(o);

            nfs::math::ArmDefaultTimedEvent(g_object.Ours(), durations[d]);
            original(g_object.Theirs(), durations[d]);

            char name[64];
            snprintf(name, sizeof name, "ArmDefaultTimedEvent[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00767A20

int ProjectionFractionOnSegmentCase() {
    using Fn = float(const float*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00767a20);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            ResetAll();
            for (unsigned slot = 0; slot < 7; ++slot) {
                const float value =
                    pass == 0 ? kQuietValues[(i + slot * 2) % kQuietValueCount]
                              : kPlain[(i + slot * 2) % kPlainCount];
                g_blockA.Seed(slot * 4, value);
            }
            if (pass == 0) {
                SeedQuiet(g_blockB, i, 3);
            } else {
                SeedPlain(g_blockB, i, 3);
            }

            const float ours = nfs::math::ProjectionFractionOnSegment(
                Array(g_blockB, true), g_blockA.Ours());
            const float theirs = original(Array(g_blockB, false),
                                          g_blockA.Theirs());
            char name[64];
            snprintf(name, sizeof name, "ProjectionFractionOnSegment");
            bad += CompareOne(name, label++, ours, theirs);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045F3C0

int NormalisePlanarCase() {
    using Fn = void(float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f3c0);

    int bad = 0;
    unsigned label = 0;
    // Врозь и на месте: длина считается до первой записи у обеих сторон,
    // но проверить это можно только вызовом.
    for (unsigned place = 0; place < 2; ++place) {
        for (unsigned pass = 0; pass < 2; ++pass) {
            for (unsigned i = 0; i < kValueCount; ++i) {
                ResetAll();
                if (pass == 0) {
                    SeedVector(g_blockA, i, 2);
                } else {
                    SeedPlain(g_blockA, i, 2);
                }

                if (place == 0) {
                    nfs::math::NormalisePlanar(Array(g_blockB, true),
                                               Array(g_blockA, true));
                    original(Array(g_blockB, false), Array(g_blockA, false));
                } else {
                    nfs::math::NormalisePlanar(Array(g_blockA, true),
                                               Array(g_blockA, true));
                    original(Array(g_blockA, false), Array(g_blockA, false));
                }

                char name[64];
                snprintf(name, sizeof name, "NormalisePlanar[%u]", label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0046BC80

int PublishSlopeIfSteepCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046bc80);

    // Единица, делённая на поле и умноженная на него же обратно, — не совсем
    // единица, и множителем она остаётся. Ноль в поле даёт бесконечность и
    // NaN дальше по цепочке; это отдельная ветка, а не порча данных.
    const float gains[] = {0.0f, kNegZero, 1.0f, 3.0f, -0.25f, 1e-20f, 1e20f,
                           kInf, kNaN};
    const float limits[] = {0.0f, kNegZero, 0.5f, -1.0f, kInf, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned g = 0; g < sizeof(gains) / sizeof(gains[0]); ++g) {
        for (unsigned l = 0; l < sizeof(limits) / sizeof(limits[0]); ++l) {
            for (unsigned i = 0; i < kPlainCount; ++i) {
                ResetAll();
                g_object.Seed(0x24, gains[g]);
                g_object.Seed(0x10, kPlain[i]);
                g_object.Seed(0x14, kPlain[(i + 3) % kPlainCount]);
                g_object.Seed(0x18, kPlain[(i + 7) % kPlainCount]);

                nfs::math::PublishSlopeIfSteep(g_object.Ours(), limits[l]);
                original(g_object.Theirs(), limits[l]);

                char name[64];
                snprintf(name, sizeof name, "PublishSlopeIfSteep[%u]",
                         label++);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0048DA30

int AngleBetweenVectorsCase() {
    using Fn = float(const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0048da30);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned j = 0; j < 5; ++j) {
                ResetAll();
                if (pass == 0) {
                    SeedVector(g_blockA, i, 3);
                    SeedVector(g_blockB, i + j * 4, 3);
                } else {
                    SeedPlain(g_blockA, i, 3);
                    SeedPlain(g_blockB, i + j * 4, 3);
                }

                const float ours = nfs::math::AngleBetweenVectors(
                    Array(g_blockA, true), Array(g_blockB, true));
                const float theirs = original(Array(g_blockA, false),
                                              Array(g_blockB, false));
                bad += CompareOne("AngleBetweenVectors", label++, ours,
                                  theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00511D90

int MapPointIntoViewportCase() {
    using Fn = void NFS_THISCALL(void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00511d90);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_object.SeedPointer(0x13c, g_blockA);
            for (unsigned slot = 0; slot < 3; ++slot) {
                const float value =
                    pass == 0 ? kValues[(i + slot * 3) % kValueCount]
                              : kPlain[(i + slot * 3) % kPlainCount];
                g_blockA.Seed(0xac + slot * 4, value);
            }
            for (unsigned slot = 0; slot < 4; ++slot) {
                const float value =
                    pass == 0 ? kValues[(i + slot * 5) % kValueCount]
                              : kPlain[(i + slot * 5) % kPlainCount];
                g_object.Seed(0x144 + slot * 4, value);
            }
            if (pass == 0) {
                SeedVector(g_blockB, i, 2);
            } else {
                SeedPlain(g_blockB, i, 2);
            }

            nfs::math::MapPointIntoViewport(g_object.Ours(),
                                            Array(g_blockB, true));
            original(g_object.Theirs(), Array(g_blockB, false));

            char name[64];
            snprintf(name, sizeof name, "MapPointIntoViewport[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C6340

int RotateThroughSquareMatrixCase() {
    using Fn = void(int, const float*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c6340);

    // Счётчик снимается до проверки, поэтому ноль ушёл бы в четыре миллиарда
    // кругов у обеих сторон разом. Ниже единицы не спускаться.
    const int counts[] = {1, 2, 3};

    int bad = 0;
    unsigned label = 0;
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            for (unsigned slot = 0; slot < 9; ++slot) {
                g_blockA.Seed(slot * 4, kValues[(i + slot) % kValueCount]);
            }
            SeedVector(g_blockB, i, 3);

            nfs::math::RotateThroughSquareMatrix(counts[c],
                                                 Array(g_blockB, true),
                                                 g_blockA.Ours(),
                                                 Array(g_blockC, true));
            original(counts[c], Array(g_blockB, false), g_blockA.Theirs(),
                     Array(g_blockC, false));

            char name[64];
            snprintf(name, sizeof name, "RotateThroughSquareMatrix[%u]",
                     label++);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00626F10

int PairHasReachedStartsCase() {
    using Fn = bool NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00626f10);

    // Ровно единица и ровно ноль нужны второму режиму, половина — границе
    // первого; всё вокруг них берётся из общего набора.
    const float points[] = {0.0f, kNegZero, 1.0f, 0.5f,  0.4999999f,
                            0.5000001f, -1.0f, kNaN, kInf};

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
                    nfs::math::PairHasReachedStarts(g_object.Ours());
                const bool theirs = original(g_object.Theirs());
                bad += CompareBool("PairHasReachedStarts", label++, ours,
                                   theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045F760

int FourComponentsWithinToleranceCase() {
    using Fn = int(const float*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f760);

    const float tolerances[] = {0.0f, kNegZero, 1e-6f, 1.0f, kInf, kNaN,
                                -1.0f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned t = 0; t < sizeof(tolerances) / sizeof(tolerances[0]); ++t) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                ResetAll();
                SeedVector(g_blockA, i, 4);
                // Совпадающие входы — отдельная ветка: без них разбор ни разу
                // не дойдёт до конца цикла.
                if (j == 0) {
                    SeedVector(g_blockB, i, 4);
                } else {
                    SeedVector(g_blockB, i + j, 4);
                }

                const int ours = nfs::math::FourComponentsWithinTolerance(
                    Array(g_blockA, true), Array(g_blockB, true),
                    tolerances[t]);
                const int theirs = original(Array(g_blockA, false),
                                            Array(g_blockB, false),
                                            tolerances[t]);
                bad += CompareInt("FourComponentsWithinTolerance", label++,
                                  ours, theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005DC1A0

int PublishClampedStickAxisCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005dc1a0);

    if (!MakeWritable(0x0091cf90u, 0x40u)) {
        return 1;
    }

    // Показание умножается на 1/32767, поэтому границы зажима стоят ровно на
    // концах короткого слова: без них второе сравнение (оригинал ведёт его от
    // округлённого, а не от широкого) вопроса не задаёт вовсе.
    const short readings[] = {0,    1,      -1,     16384, -16384,
                              32766, 32767, -32767, -32768, 12345};

    int bad = 0;
    for (unsigned r = 0; r < sizeof(readings) / sizeof(readings[0]); ++r) {
        g_stick.Fill(0xcd);
        g_blockA.Fill(0xa5);
        g_blockB.Fill(0x5a);
        g_blockA.SeedPointer(0x10, g_blockB);
        g_blockB.SeedShort(0xb8, readings[r]);

        *reinterpret_cast<void**>(0x0091cf90u) = g_blockA.Ours();
        nfs::math::PublishClampedStickAxis(g_stick.Ours());
        *reinterpret_cast<void**>(0x0091cf90u) = g_blockA.Theirs();
        original(g_stick.Theirs());

        char name[64];
        snprintf(name, sizeof name, "PublishClampedStickAxis[%u]", r);
        bad += g_stick.Compare(name);
        bad += g_blockA.Compare(name);
        bad += g_blockB.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x006C9510

int PointInsideSixPlanesCase() {
    using Fn = bool NFS_THISCALL(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c9510);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned plane = 0; plane < 6; ++plane) {
                ResetAll();
                // Шесть плоскостей по шестнадцать байт: одна из шести уводит
                // наружу, остальные внутрь — иначе цикл всегда рвётся первой.
                for (unsigned p = 0; p < 6; ++p) {
                    for (unsigned slot = 0; slot < 4; ++slot) {
                        const bool outward = p == plane;
                        float value = outward ? -1.0f : 1.0f;
                        if (pass == 0 && slot == 3) {
                            value = kValues[(i + p) % kValueCount];
                        }
                        g_object.Seed(p * 0x10 + slot * 4, value);
                    }
                }
                for (unsigned slot = 0; slot < 4; ++slot) {
                    const float value =
                        pass == 0 ? kValues[(i + slot * 3) % kValueCount]
                                  : kPlain[(i + slot * 3) % kPlainCount];
                    g_blockA.Seed(kArray + slot * 4, value);
                }

                const bool ours = nfs::math::PointInsideSixPlanes(
                    g_object.Ours(), Array(g_blockA, true));
                const bool theirs = original(g_object.Theirs(),
                                             Array(g_blockA, false));
                bad += CompareBool("PointInsideSixPlanes", label++, ours,
                                   theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00738560

int CompareByFirstThenSecondCase() {
    using Fn = int(const float* const*, const float* const*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00738560);

    const float leads[] = {0.0f, kNegZero, 1.0f, -1.0f, 1e30f, kNaN, kInf,
                           kNegInf};

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < sizeof(leads) / sizeof(leads[0]); ++a) {
        for (unsigned b = 0; b < sizeof(leads) / sizeof(leads[0]); ++b) {
            for (unsigned t = 0; t < sizeof(leads) / sizeof(leads[0]); ++t) {
                ResetAll();
                // Ручки: слово в блоке, за которым лежит адрес пары.
                g_blockC.SeedPointer(0x00, g_blockA, kArray);
                g_blockC.SeedPointer(0x04, g_blockB, kArray);
                g_blockA.Seed(kArray + 0, leads[a]);
                g_blockA.Seed(kArray + 4, leads[t]);
                g_blockB.Seed(kArray + 0, leads[b]);
                g_blockB.Seed(kArray + 4, leads[(t + 3) % 8]);

                const int ours = nfs::math::CompareByFirstThenSecond(
                    reinterpret_cast<const float* const*>(
                        static_cast<char*>(g_blockC.Ours()) + 0x00),
                    reinterpret_cast<const float* const*>(
                        static_cast<char*>(g_blockC.Ours()) + 0x04));
                const int theirs = original(
                    reinterpret_cast<const float* const*>(
                        static_cast<char*>(g_blockC.Theirs()) + 0x00),
                    reinterpret_cast<const float* const*>(
                        static_cast<char*>(g_blockC.Theirs()) + 0x04));
                bad += CompareInt("CompareByFirstThenSecond", label++, ours,
                                  theirs);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004949a0, "UnpackBytesThroughBlock",
              UnpackBytesThroughBlockCase);
NFS_DIFF_CASE(0x006c9f20, "ShapeAxisIntoRange", ShapeAxisIntoRangeCase);
NFS_DIFF_CASE(0x007681a0, "OpenSpanRecord", OpenSpanRecordCase);
NFS_DIFF_CASE(0x005b0080, "ApplyTransformToPoint", ApplyTransformToPointCase);
NFS_DIFF_CASE(0x0073def0, "ArmDefaultTimedEvent", ArmDefaultTimedEventCase);
NFS_DIFF_CASE(0x00767a20, "ProjectionFractionOnSegment",
              ProjectionFractionOnSegmentCase);
NFS_DIFF_CASE(0x0045f3c0, "NormalisePlanar", NormalisePlanarCase);
NFS_DIFF_CASE(0x0046bc80, "PublishSlopeIfSteep", PublishSlopeIfSteepCase);
NFS_DIFF_CASE(0x0048da30, "AngleBetweenVectors", AngleBetweenVectorsCase);
NFS_DIFF_CASE(0x00511d90, "MapPointIntoViewport", MapPointIntoViewportCase);
NFS_DIFF_CASE(0x005c6340, "RotateThroughSquareMatrix",
              RotateThroughSquareMatrixCase);
NFS_DIFF_CASE(0x00626f10, "PairHasReachedStarts", PairHasReachedStartsCase);
NFS_DIFF_CASE(0x0045f760, "FourComponentsWithinTolerance",
              FourComponentsWithinToleranceCase);
NFS_DIFF_CASE(0x005dc1a0, "PublishClampedStickAxis",
              PublishClampedStickAxisCase);
NFS_DIFF_CASE(0x006c9510, "PointInsideSixPlanes", PointInsideSixPlanesCase);
NFS_DIFF_CASE(0x00738560, "CompareByFirstThenSecond",
              CompareByFirstThenSecondCase);
