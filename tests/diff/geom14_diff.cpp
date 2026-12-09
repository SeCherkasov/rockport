#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom14.cpp — семи подмен четырнадцатой полосы, и
// восьмым к ним потребитель второй копии детерминанта из
// tests/diff/implementations/invertmatrix4x4.cpp: обращение матрицы четыре на четыре,
// которое читает ответ детерминанта прямо со стека сопроцессора и потому
// связано с ним одной правкой.
//
// Наружу все семь не зовут; восьмая зовёт внутрь образа, на тот самый
// детерминант, и стенду это не мешает — импортов там нет.
//
// Особого разбора требуют три вещи.
//
// Первая — `MatrixDeterminantStacked` (0x005C8D40). Это то же разложение, что
// и в geom13, по второму адресу и с матрицей со стека; ответ у неё точно так
// же остаётся в st(0) во всю ширину, а разливает она в кадр ровно три
// величины из восьми — `fstp [esp]` на 0x005C8D7B, `fstp [esp+0xc]` на
// 0x005C8D84 и `fstp [esp+0x4]` на 0x005C8D96. Сверяется во всю ширину
// регистра.
//
// Вторая — `InvertMatrix4x4_5c8e70` (0x005C8E70). Она обращает матрицу **на
// месте**, поэтому пара блоков сравнивается после вызова целиком, а не по
// ответу: ответа у неё нет. Сингулярную матрицу оригинал оставляет как есть,
// и это отдельная ветвь, которую надо пройти: набор входов несёт и вырожденные
// матрицы, и почти вырожденные.
//
// Третья — `RecordNonZeroLevels` (0x0073E3E0). У неё цепочка из двух
// указателей до каждого значения и две глобали тика. Указатели сажаются
// `SeedPointer`, глобали ставятся заново перед каждой стороной.
//
// `QuaternionToAffine` подменена по двум адресам сразу — 0x005CA910 и
// 0x005CE240, — и обе копии разбираются: тела у оригинала одинаковы, но
// проверять это на слово нельзя.

namespace nfs::math {

void TurnVectorByQuaternion(const void* quaternion, const void* vector,
                            void* result);
void UnpackBytesToVector(unsigned packed, const void* offset,
                         const void* scale, const void* bias, void* result);
void QuaternionToAffine(const void* quaternion, void* result);
void NFS_THISCALL RecordNonZeroLevels(void* self);
long double MatrixDeterminantStacked(const void* matrix);
bool IntersectSegmentWithPlane(const void* planePoint, const void* segmentEnd,
                               const void* segmentStart, const void* normal,
                               void* crossing, void* parameter);

}  // namespace nfs::math

namespace nfs::dead {
void InvertMatrix4x4_5c8e70(void* matrix);
}  // namespace nfs::dead

namespace {

using ::nfs::diff::CompareInt;
using ::nfs::diff::CompareWords;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::ResetCoprocessor;
using ::nfs::diff::Twin;

Twin<0x200> g_self;
Twin<0x80> g_a;
Twin<0x80> g_b;
Twin<0x80> g_c;
Twin<0x80> g_d;
Twin<0x80> g_out;

void ResetAll() {
    g_self.Fill(0xcd);
    g_a.Fill(0xa5);
    g_b.Fill(0x5a);
    g_c.Fill(0x93);
    g_d.Fill(0x6b);
    g_out.Fill(0x3c);
}

int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return CompareWords(label, &ours, &theirs, 10);
}

const float kPlain[] = {0.0f,  1.0f,   -1.0f, 0.5f,  -0.25f, 3.0f,
                        -7.5f, 100.0f, 1e-8f, 1e8f,  0.1f,   -0.3f,
                        0.35f, 0.7f,   0.75f, -2.5f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// ---------------------------------------------------------- 0x0048DFB0

int TurnVectorByQuaternionCase() {
    using Fn = void(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0048dfb0u);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned step = 1; step < 5; ++step) {
            ResetAll();
            for (unsigned f = 0; f < 4; ++f) {
                g_a.Seed(f * 4, kPlain[(base + f * step) % kPlainCount]);
            }
            for (unsigned f = 0; f < 3; ++f) {
                g_b.Seed(f * 4, kPlain[(base + 7 + f * step) % kPlainCount]);
            }
            nfs::math::TurnVectorByQuaternion(g_a.Ours(), g_b.Ours(),
                                              g_out.Ours());
            original(g_a.Theirs(), g_b.Theirs(), g_out.Theirs());

            char name[64];
            snprintf(name, sizeof name, "TurnVectorByQuaternion[%u]", label++);
            bad += g_out.Compare(name);
            bad += g_a.Compare(name);
            bad += g_b.Compare(name);
        }
    }

    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        for (unsigned f = 0; f < 4; ++f) {
            g_a.Seed(f * 4, kQuietValues[(base + f) % kQuietValueCount]);
        }
        for (unsigned f = 0; f < 3; ++f) {
            g_b.Seed(f * 4, kQuietValues[(base + 4 + f) % kQuietValueCount]);
        }
        nfs::math::TurnVectorByQuaternion(g_a.Ours(), g_b.Ours(), g_out.Ours());
        original(g_a.Theirs(), g_b.Theirs(), g_out.Theirs());

        char name[64];
        snprintf(name, sizeof name, "TurnVectorByQuaternion.special[%u]",
                 label++);
        bad += g_out.Compare(name);
    }

    // Приёмник поверх источника: оригинал вычитывает и кватернион, и вектор
    // прежде первой записи.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        ResetAll();
        for (unsigned f = 0; f < 4; ++f) {
            g_a.Seed(f * 4, kPlain[(base + f) % kPlainCount]);
            g_a.Seed(0x20 + f * 4, kPlain[(base + 5 + f) % kPlainCount]);
        }
        char* const ours = static_cast<char*>(g_a.Ours());
        char* const theirs = static_cast<char*>(g_a.Theirs());
        nfs::math::TurnVectorByQuaternion(ours, ours + 0x20, ours + 0x20);
        original(theirs, theirs + 0x20, theirs + 0x20);

        char name[64];
        snprintf(name, sizeof name, "TurnVectorByQuaternion.alias[%u]",
                 label++);
        bad += g_a.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C82E0

int UnpackBytesToVectorCase() {
    using Fn = void(unsigned, const void*, const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c82e0u);

    const unsigned packedValues[] = {0x00000000u, 0xffffffffu, 0x00ff8000u,
                                     0x12345678u, 0x000000ffu, 0x00ff0000u,
                                     0x0000ff00u, 0xabcdef01u};
    const unsigned packedCount = sizeof packedValues / sizeof packedValues[0];

    int bad = 0;
    unsigned label = 0;
    // Каждый из трёх указателей проверяется и на null, и на значение: восемь
    // сочетаний, и все восемь у оригинала — отдельные ветви.
    for (unsigned mask = 0; mask < 8; ++mask) {
        for (unsigned p = 0; p < packedCount; ++p) {
            for (unsigned base = 0; base < kPlainCount; ++base) {
                ResetAll();
                for (unsigned f = 0; f < 3; ++f) {
                    g_a.Seed(f * 4, kPlain[(base + f) % kPlainCount]);
                    g_b.Seed(f * 4, kPlain[(base + 3 + f) % kPlainCount]);
                    g_c.Seed(f * 4, kPlain[(base + 6 + f) % kPlainCount]);
                }
                const void* offsetOurs =
                    (mask & 1) ? g_a.Ours() : nullptr;
                const void* scaleOurs = (mask & 2) ? g_b.Ours() : nullptr;
                const void* biasOurs = (mask & 4) ? g_c.Ours() : nullptr;
                const void* offsetTheirs =
                    (mask & 1) ? g_a.Theirs() : nullptr;
                const void* scaleTheirs = (mask & 2) ? g_b.Theirs() : nullptr;
                const void* biasTheirs = (mask & 4) ? g_c.Theirs() : nullptr;

                nfs::math::UnpackBytesToVector(packedValues[p], offsetOurs,
                                               scaleOurs, biasOurs,
                                               g_out.Ours());
                original(packedValues[p], offsetTheirs, scaleTheirs,
                         biasTheirs, g_out.Theirs());

                char name[64];
                snprintf(name, sizeof name, "UnpackBytesToVector[%u]",
                         label++);
                bad += g_out.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005CA910

int QuaternionToAffineAt(unsigned address, const char* what) {
    using Fn = void(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned step = 1; step < 5; ++step) {
            ResetAll();
            for (unsigned f = 0; f < 4; ++f) {
                g_a.Seed(f * 4, kPlain[(base + f * step) % kPlainCount]);
            }
            nfs::math::QuaternionToAffine(g_a.Ours(), g_out.Ours());
            original(g_a.Theirs(), g_out.Theirs());

            char name[72];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_out.Compare(name);
            bad += g_a.Compare(name);
        }
    }

    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        for (unsigned f = 0; f < 4; ++f) {
            g_a.Seed(f * 4, kQuietValues[(base + f) % kQuietValueCount]);
        }
        nfs::math::QuaternionToAffine(g_a.Ours(), g_out.Ours());
        original(g_a.Theirs(), g_out.Theirs());

        char name[72];
        snprintf(name, sizeof name, "%s.special[%u]", what, label++);
        bad += g_out.Compare(name);
    }
    return bad;
}

int QuaternionToAffineFirstCase() {
    return QuaternionToAffineAt(0x005ca910u, "QuaternionToAffine.5ca910");
}

int QuaternionToAffineSecondCase() {
    return QuaternionToAffineAt(0x005ce240u, "QuaternionToAffine.5ce240");
}

// ---------------------------------------------------------- 0x0073E3E0

// Три канала, до каждого два указателя: self+0x1C8 (0x1C4, 0x1C0) даёт запись
// канала, у неё по +0x00 лежит носитель, у носителя по +0x08 — держатель
// уровня, а уровень по +0x44.
int RecordNonZeroLevelsCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073e3e0u);

    if (!MakeWritable(0x00925ae8u, 4) || !MakeWritable(0x00925b14u, 4)) {
        printf("    RecordNonZeroLevels: глобали не открылись на запись\n");
        return 1;
    }

    // Записи каналов и носители под них лежат в собственном блоке: каждому
    // каналу отводится 0x20 байт записи, 0x20 байт носителя и 0x60 байт
    // держателя уровня.
    static Twin<0x300> channels;

    int bad = 0;
    unsigned label = 0;
    const unsigned ticks[] = {0u, 1u, 0x1000u, 0x7fffffffu};
    const unsigned tickCount = sizeof ticks / sizeof ticks[0];

    for (unsigned base = 0; base < kValueCount; ++base) {
        for (unsigned t = 0; t < tickCount; ++t) {
            ResetAll();
            channels.Fill(0x71);

            for (unsigned channel = 0; channel < 3; ++channel) {
                const unsigned record = channel * 0x100;
                const unsigned carrier = record + 0x20;
                const unsigned holder = record + 0x40;
                channels.SeedPointer(record + 0x00, channels, carrier);
                channels.SeedPointer(carrier + 0x08, channels, holder);
                channels.Seed(holder + 0x44,
                              kValues[(base + channel * 4) % kValueCount]);
            }
            // 0x1C0 — третий канал, 0x1C4 — второй, 0x1C8 — первый.
            g_self.SeedPointer(0x1c0, channels, 0x200);
            g_self.SeedPointer(0x1c4, channels, 0x100);
            g_self.SeedPointer(0x1c8, channels, 0x000);

            *reinterpret_cast<unsigned*>(0x00925ae8u) = ticks[t];
            *reinterpret_cast<unsigned*>(0x00925b14u) = ticks[t] ^ 0x55u;
            nfs::math::RecordNonZeroLevels(g_self.Ours());

            *reinterpret_cast<unsigned*>(0x00925ae8u) = ticks[t];
            *reinterpret_cast<unsigned*>(0x00925b14u) = ticks[t] ^ 0x55u;
            original(g_self.Theirs());

            char name[72];
            snprintf(name, sizeof name, "RecordNonZeroLevels[%u]", label++);
            bad += channels.Compare(name);
            bad += g_self.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C8D40

int MatrixDeterminantStackedCase() {
    using WideFn = long double(const void*);
    WideFn* const original = nfs::OriginalAt<WideFn>(0x005c8d40u);
    WideFn* const ours = &nfs::math::MatrixDeterminantStacked;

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

            bad += CompareWide("MatrixDeterminantStacked", label++, mine,
                               theirs);
            bad += g_self.Compare("MatrixDeterminantStacked");
        }
    }

    // Особое значение по одному на матрицу: два не-числа в одном выражении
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

            bad += CompareWide("MatrixDeterminantStacked.special", label++,
                               mine, theirs);
            bad += g_self.Compare("MatrixDeterminantStacked.special");
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C8E70

// Матрицы, на которых обращение обязано пройти обе свои ветви: невырожденные,
// точно вырожденные и почти вырожденные — определитель у последних лежит
// вокруг предела 1e-5, на котором оригинал уходит ни с чем.
void SeedMatrix(Twin<0x200>& block, unsigned kind, unsigned base) {
    for (unsigned f = 0; f < 16; ++f) { block.Seed(f * 4, 0.0f); }
    switch (kind % 5) {
    case 0:  // единичная, слегка сдвинутая
        for (unsigned r = 0; r < 4; ++r) {
            block.Seed(r * 0x10 + r * 4, 1.0f + 0.1f * static_cast<float>(r));
        }
        block.Seed(0x04, 0.25f);
        block.Seed(0x18, -0.5f);
        break;
    case 1:  // плотная, из неудобных чисел
        for (unsigned f = 0; f < 16; ++f) {
            block.Seed(f * 4, kPlain[(base + f * 3) % kPlainCount]);
        }
        break;
    case 2:  // вырожденная: две строки совпадают
        for (unsigned f = 0; f < 16; ++f) {
            block.Seed(f * 4, kPlain[(base + f) % kPlainCount]);
        }
        for (unsigned c = 0; c < 4; ++c) {
            block.Seed(0x10 + c * 4, kPlain[(base + c) % kPlainCount]);
        }
        break;
    case 3:  // нулевая
        break;
    default: {  // почти вырожденная: определитель около предела
        const float small = 1e-6f * static_cast<float>(base + 1);
        for (unsigned r = 0; r < 4; ++r) { block.Seed(r * 0x10 + r * 4, 1.0f); }
        block.Seed(0x00, small);
        break;
    }
    }
}

int InvertMatrix4x4Case() {
    using Fn = void(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c8e70u);

    static Twin<0x200> matrix;

    int bad = 0;
    unsigned label = 0;
    for (unsigned kind = 0; kind < 5; ++kind) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            matrix.Fill(0x17);
            SeedMatrix(matrix, kind, base);
            nfs::dead::InvertMatrix4x4_5c8e70(matrix.Ours());
            ResetCoprocessor();
            original(matrix.Theirs());
            ResetCoprocessor();

            char name[72];
            snprintf(name, sizeof name, "InvertMatrix4x4[%u.%u]", kind,
                     label++);
            bad += matrix.Compare(name);
        }
    }

    // Особые значения — по одному на матрицу, поверх плотной.
    for (unsigned cell = 0; cell < 16; ++cell) {
        for (unsigned v = 0; v < kQuietValueCount; ++v) {
            matrix.Fill(0x17);
            SeedMatrix(matrix, 1, cell);
            matrix.Seed(cell * 4, kQuietValues[v]);
            nfs::dead::InvertMatrix4x4_5c8e70(matrix.Ours());
            ResetCoprocessor();
            original(matrix.Theirs());
            ResetCoprocessor();

            char name[72];
            snprintf(name, sizeof name, "InvertMatrix4x4.special[%u]",
                     label++);
            bad += matrix.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x007677D0

int IntersectSegmentWithPlaneCase() {
    using Fn = bool(const void*, const void*, const void*, const void*, void*,
                    void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007677d0u);

    int bad = 0;
    unsigned label = 0;
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned step = 1; step < 6; ++step) {
            ResetAll();
            for (unsigned f = 0; f < 3; ++f) {
                g_a.Seed(f * 4, kPlain[(base + f * step) % kPlainCount]);
                g_b.Seed(f * 4, kPlain[(base + 4 + f * step) % kPlainCount]);
                g_c.Seed(f * 4, kPlain[(base + 8 + f * step) % kPlainCount]);
                g_d.Seed(f * 4, kPlain[(base + 12 + f * step) % kPlainCount]);
            }
            const bool mine = nfs::math::IntersectSegmentWithPlane(
                g_a.Ours(), g_b.Ours(), g_c.Ours(), g_d.Ours(), g_out.Ours(),
                static_cast<char*>(g_out.Ours()) + 0x20);
            const bool theirs = original(
                g_a.Theirs(), g_b.Theirs(), g_c.Theirs(), g_d.Theirs(),
                g_out.Theirs(), static_cast<char*>(g_out.Theirs()) + 0x20);

            char name[72];
            snprintf(name, sizeof name, "IntersectSegmentWithPlane");
            bad += CompareInt(name, label++, mine ? 1 : 0, theirs ? 1 : 0);
            bad += g_out.Compare(name);
            bad += g_a.Compare(name);
            bad += g_b.Compare(name);
            bad += g_c.Compare(name);
            bad += g_d.Compare(name);
        }
    }

    // Нулевой знаменатель — отрезок вдоль плоскости, отдельная ветвь; и
    // особые значения по всем четырём точкам.
    for (unsigned base = 0; base < kQuietValueCount; ++base) {
        ResetAll();
        for (unsigned f = 0; f < 3; ++f) {
            g_a.Seed(f * 4, kQuietValues[(base + f) % kQuietValueCount]);
            g_b.Seed(f * 4, kQuietValues[(base + 3 + f) % kQuietValueCount]);
            g_c.Seed(f * 4, kQuietValues[(base + 6 + f) % kQuietValueCount]);
            g_d.Seed(f * 4, 0.0f);
        }
        const bool mine = nfs::math::IntersectSegmentWithPlane(
            g_a.Ours(), g_b.Ours(), g_c.Ours(), g_d.Ours(), g_out.Ours(),
            static_cast<char*>(g_out.Ours()) + 0x20);
        const bool theirs = original(
            g_a.Theirs(), g_b.Theirs(), g_c.Theirs(), g_d.Theirs(),
            g_out.Theirs(), static_cast<char*>(g_out.Theirs()) + 0x20);

        bad += CompareInt("IntersectSegmentWithPlane.flat", label,
                          mine ? 1 : 0, theirs ? 1 : 0);
        char name[72];
        snprintf(name, sizeof name, "IntersectSegmentWithPlane.flat[%u]",
                 label++);
        bad += g_out.Compare(name);
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0048dfb0, "TurnVectorByQuaternion", TurnVectorByQuaternionCase);
NFS_DIFF_CASE(0x005c82e0, "UnpackBytesToVector", UnpackBytesToVectorCase);
NFS_DIFF_CASE(0x005ca910, "QuaternionToAffine", QuaternionToAffineFirstCase);
NFS_DIFF_CASE(0x005ce240, "QuaternionToAffine.twin",
              QuaternionToAffineSecondCase);
NFS_DIFF_CASE(0x0073e3e0, "RecordNonZeroLevels", RecordNonZeroLevelsCase);
NFS_DIFF_CASE(0x005c8d40, "MatrixDeterminantStacked",
              MatrixDeterminantStackedCase);
NFS_DIFF_CASE(0x005c8e70, "InvertMatrix4x4", InvertMatrix4x4Case);
NFS_DIFF_CASE(0x007677d0, "IntersectSegmentWithPlane",
              IntersectSegmentWithPlaneCase);
