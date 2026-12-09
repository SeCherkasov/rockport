#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom34.cpp — трёх подмен тридцать четвёртой полосы.
// Все три отвечают на один вопрос: лежит ли точка внутри замкнутого кольца
// углов, — и все три суть одно и то же тело под разными соглашениями.
// 0x007244F0 берёт точку в eax и число углов в ecx, кольцо со стека, а edx у
// неё пустой; 0x004601B0 берёт все три со стека; 0x00460460 ходит по углам в
// шестнадцать байт вместо восьми. Наружу полоса не зовёт и в память не пишет
// вовсе, поэтому сверяется ответ и неприкосновенность обоих входов.
//
// Что здесь надо проверить нарочно:
//
// **Полярность всех четырёх сравнений строки.** Каждое из них решает, спорит
// ли ребро со строкой точки, и у каждого своя маска. Два стоя́т маской 0x41 с
// `jp` (0x00460200 и 0x00460224): «больше» и «несравнимы» уходят одной
// чётностью, и оба оставляют ребро в покое — это обычное `<=`, а не отрицание
// `>`. Два других стоя́т маской 0x5 (0x00460211 с `jnp`, 0x00460231 с `jp`):
// «больше», «равно» и «несравнимы» на одной чётности, и остаётся обычное `<`.
// Записанное отрицанием, первое из четырёх пускает не-число туда, куда
// оригинал его не пускает, и контур течёт по одной строке. Поэтому не-число
// ставится по очереди в каждую из двух составляющих точки и в каждый угол.
//
// **Порог самого пересечения.** Оно сравнивается маской 0x41 с `jne`
// (0x00460253), где на своей ветке остаётся одно «больше»: не-число ответ не
// переворачивает. Считается пересечение целиком на стеке сопроцессора и в
// память не ложится ни разу, так что округления посреди у него нет — но
// слышно это только на неудобных числах, и решётка десятичных долей здесь
// поэтому обязательна.
//
// **Граница развёртки.** Оригинал крутит по четыре угла за оборот, пока их
// остаётся не меньше четырёх, и добирает остаток по одному. Число углов
// поэтому идёт от нуля до восьми у каждого кольца: ноль и три не доходят до
// развёртки вовсе, четыре и восемь состоят из неё одной, пять, шесть и семь
// разрезаются между нею и остатком.
//
// **Кольца, которые не выпуклы и не замкнуты обходом.** Стрелка с вырезом,
// бабочка с самопересечением, отрезок из четырёх углов на одной строке
// (горизонтальное ребро, у которого знаменатель пересечения — нуль) и кольцо
// с повторённым углом: все они кольца законные, и ответ у них считается тем
// же обходом.

namespace nfs::math {

bool NFS_REGPARM3 PointInsideRing(const void* point, int, int count,
                                  const void* ring);
bool PointInsideRingOnStack(const void* point, const void* ring, int count);
bool PointInsideWideRing(const void* point, const void* ring, int count);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

Twin<0x100> g_ring;
Twin<0x20> g_point;

// Решётка неудобных чисел: на точных двоичных значениях ни округление, ни
// порядок сложения не слышны по построению.
const float kPlain[] = {0.0f,  0.35f, 0.7f,  1.0f,  1.5f,  2.0f,
                        2.5f,  3.7f,  4.0f,  -1.0f, -0.3f, 0.1f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// Кольца: пары «вдоль, поперёк» подряд.
const float kSquare[] = {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
const float kTriangle[] = {0.0f, 0.0f, 2.0f, 0.0f, 1.0f, 2.0f};
const float kArrow[] = {0.0f, 0.0f, 4.0f, 0.0f, 2.0f, 2.0f,
                        4.0f, 4.0f, 0.0f, 4.0f};
const float kFlat[] = {0.0f, 1.0f, 1.0f, 1.0f, 2.0f, 1.0f, 3.0f, 1.0f};
const float kOctagon[] = {0.0f, 1.0f, 1.0f, 0.0f, 2.0f, 0.0f, 3.0f, 1.0f,
                          3.0f, 2.0f, 2.0f, 3.0f, 1.0f, 3.0f, 0.0f, 2.0f};
const float kClockwise[] = {0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f};
const float kBowtie[] = {0.0f, 0.0f, 2.0f, 2.0f, 2.0f, 0.0f, 0.0f, 2.0f};
const float kRepeated[] = {1.0f, 1.0f, 1.0f, 1.0f, 2.0f, 2.0f, 0.0f, 2.0f};
const float kDecimal[] = {0.1f,  0.35f, 3.7f,  0.35f, 2.5f,
                          2.7f,  0.7f,  1.5f,  -0.3f, 0.7f};

struct Shape {
    const char* name;
    const float* pairs;
    unsigned count;
};

const Shape kShapes[] = {
    {"square", kSquare, 4},       {"triangle", kTriangle, 3},
    {"arrow", kArrow, 5},         {"flat", kFlat, 4},
    {"octagon", kOctagon, 8},     {"clockwise", kClockwise, 4},
    {"bowtie", kBowtie, 4},       {"repeated", kRepeated, 4},
    {"decimal", kDecimal, 5},
};
const unsigned kShapeCount = sizeof(kShapes) / sizeof(kShapes[0]);

// Один и тот же обход под тремя соглашениями сводится к одной подписи.
typedef bool (*Walk)(const void* point, const void* ring, int count);

bool OursRing(const void* point, const void* ring, int count) {
    return nfs::math::PointInsideRing(point, 0, count, ring);
}

bool TheirsRing(const void* point, const void* ring, int count) {
    using Fn = bool NFS_REGPARM3(const void*, int, int, const void*);
    return nfs::OriginalAt<Fn>(0x007244f0u)(point, 0, count, ring);
}

bool TheirsRingOnStack(const void* point, const void* ring, int count) {
    using Fn = bool(const void*, const void*, int);
    return nfs::OriginalAt<Fn>(0x004601b0u)(point, ring, count);
}

bool TheirsWideRing(const void* point, const void* ring, int count) {
    using Fn = bool(const void*, const void*, int);
    return nfs::OriginalAt<Fn>(0x00460460u)(point, ring, count);
}

void SeedRing(const Shape& shape, unsigned stride) {
    g_ring.Fill(0x5a);
    for (unsigned corner = 0; corner < shape.count; ++corner) {
        g_ring.Seed(corner * stride + 0, shape.pairs[corner * 2 + 0]);
        g_ring.Seed(corner * stride + 4, shape.pairs[corner * 2 + 1]);
    }
}

int RunOne(const char* what, unsigned& label, Walk ours, Walk theirs,
           int count) {
    const bool mine = ours(g_point.Ours(), g_ring.Ours(), count);
    const bool other = theirs(g_point.Theirs(), g_ring.Theirs(), count);
    int bad = CompareBool(what, label++, mine, other);
    bad += g_ring.Compare(what);
    bad += g_point.Compare(what);
    return bad;
}

int WalkCase(const char* what, Walk ours, Walk theirs, unsigned stride) {
    int bad = 0;
    unsigned label = 0;

    // Обычные точки против каждого кольца, и число углов от нуля до полного:
    // ноль и три остаются в остатке, четыре и восемь идут развёрткой целиком,
    // пять, шесть и семь разрезаются между нею и остатком.
    for (unsigned shape = 0; shape < kShapeCount; ++shape) {
        for (unsigned count = 0; count <= kShapes[shape].count; ++count) {
            for (unsigned lead = 0; lead < kPlainCount; ++lead) {
                for (unsigned across = 0; across < kPlainCount; ++across) {
                    SeedRing(kShapes[shape], stride);
                    g_point.Fill(0xcd);
                    g_point.Seed(0x00, kPlain[lead]);
                    g_point.Seed(0x04, kPlain[across]);
                    bad += RunOne(what, label, ours, theirs,
                                  static_cast<int>(count));
                }
            }
        }
    }

    // Точка ровно на строке каждого угла и ровно в нём самом: «равно» у обеих
    // масок уходит своей веткой, и промах здесь виден только так.
    for (unsigned shape = 0; shape < kShapeCount; ++shape) {
        const Shape& ring = kShapes[shape];
        for (unsigned corner = 0; corner < ring.count; ++corner) {
            for (unsigned lead = 0; lead < kPlainCount; ++lead) {
                SeedRing(ring, stride);
                g_point.Fill(0xcd);
                g_point.Seed(0x00, kPlain[lead]);
                g_point.Seed(0x04, ring.pairs[corner * 2 + 1]);
                bad += RunOne(what, label, ours, theirs,
                              static_cast<int>(ring.count));
            }
            SeedRing(ring, stride);
            g_point.Fill(0xcd);
            g_point.Seed(0x00, ring.pairs[corner * 2 + 0]);
            g_point.Seed(0x04, ring.pairs[corner * 2 + 1]);
            bad += RunOne(what, label, ours, theirs,
                          static_cast<int>(ring.count));
        }
    }

    // Особые значения в точке: по одному на прогон, сперва вдоль, потом
    // поперёк. Не-число поперёк спрашивает обе маски углов разом.
    for (unsigned shape = 0; shape < kShapeCount; ++shape) {
        for (unsigned slot = 0; slot < 2; ++slot) {
            for (unsigned value = 0; value < kValueCount; ++value) {
                SeedRing(kShapes[shape], stride);
                g_point.Fill(0xcd);
                g_point.Seed(0x00, kPlain[value % kPlainCount]);
                g_point.Seed(0x04, kPlain[(value + 3) % kPlainCount]);
                g_point.Seed(slot * 4, kValues[value]);
                bad += RunOne(what, label, ours, theirs,
                              static_cast<int>(kShapes[shape].count));
            }
        }
    }

    // Особые значения в кольце: по одному углу и по одной составляющей за
    // прогон, точка при этом обычная. Это тот самый случай, ради которого
    // маски разбирались по адресам.
    for (unsigned shape = 0; shape < kShapeCount; ++shape) {
        const Shape& ring = kShapes[shape];
        for (unsigned corner = 0; corner < ring.count; ++corner) {
            for (unsigned slot = 0; slot < 2; ++slot) {
                for (unsigned value = 0; value < kValueCount; ++value) {
                    SeedRing(ring, stride);
                    g_ring.Seed(corner * stride + slot * 4, kValues[value]);
                    g_point.Fill(0xcd);
                    g_point.Seed(0x00, kPlain[value % kPlainCount]);
                    g_point.Seed(0x04, kPlain[(value + 5) % kPlainCount]);
                    bad += RunOne(what, label, ours, theirs,
                                  static_cast<int>(ring.count));
                }
            }
        }
    }

    return bad;
}

int PointInsideRingCase() {
    return WalkCase("PointInsideRing", OursRing, TheirsRing, 8);
}

int PointInsideRingOnStackCase() {
    return WalkCase("PointInsideRingOnStack", nfs::math::PointInsideRingOnStack,
                    TheirsRingOnStack, 8);
}

int PointInsideWideRingCase() {
    return WalkCase("PointInsideWideRing", nfs::math::PointInsideWideRing,
                    TheirsWideRing, 0x10);
}

}  // namespace

NFS_DIFF_CASE(0x007244f0, "PointInsideRing", PointInsideRingCase);
NFS_DIFF_CASE(0x004601b0, "PointInsideRingOnStack", PointInsideRingOnStackCase);
NFS_DIFF_CASE(0x00460460, "PointInsideWideRing", PointInsideWideRingCase);
