#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom24.cpp — трёх подмен двадцать четвёртой
// полосы: поворота вектора кватернионом со сдвигом, поворота вокруг оси в
// виде полной матрицы четыре на четыре и проверки пересечения двух отрезков
// в плоскости земли.
//
// Наружу полоса не зовёт вовсе. Из образа берутся ноль по 0x00890968,
// единица по 0x0089096C, градус в радианах по 0x0089551C и допуск ±0.0001 по
// 0x008A355C и 0x00891218.
//
// Что здесь надо проверить нарочно:
//
// **Приёмник поверх сдвига.** Поворот со сдвигом пишет каждую составляющую
// дважды и во второй раз читает сдвиг из памяти уже после первой записи.
// Приёмник, положенный на сдвиг, у оригинала поэтому складывает повёрнутое
// само с собой; проверяется это раскладкой «поверх» и «со сдвигом внутрь».
//
// **Ведущая составляющая читается округлённой, две другие широкими.**
// `fst [esp+0x28]` на 0x005CB1DB кладёт округлённую копию только для первой;
// вторая и третья остаются на стеке во всю ширину, когда к ним прибавляется
// сдвиг. Слышно это на решётке десятичных долей.
//
// **Угол, сведённый к нулю.** Поворот вокруг оси сравнивает УЖЕ округлённое
// произведение угла на градус (маска 0x44 с `jp` на 0x0049422F), поэтому
// маленький, но ненулевой угол в единичную матрицу не уходит, а угол,
// произведение которого округляется в ноль, — уходит. В наборе стоя́т и ноль,
// и 1e-30, и не-число.
//
// **Ось нулевой длины.** Обратная длина считается делением единицы на корень
// суммы квадратов, и защиты от нуля нет: получается бесконечность, а из неё
// не-число. Такая ось в наборе есть.
//
// **Все восемь сравнений у пересечения.** Знаменатель проверяется маской
// 0x44 с `jnp` (0x007672E9) — точный ноль отказ, не-число проходит. Каждый из
// двух параметров проверяется четырьмя сравнениями: нижний допуск маской 0x1
// с `jne`, верхняя граница маской 0x41 с `jnp`, верхний допуск маской 0x41 с
// `jp` и нижняя граница маской 0x1 с `jne`. Первый параметр при этом
// сравнивается с допуском ШИРОКИМ, а с границей — округлённым (`fst
// [esp+0x28]` на 0x0076731C); у второго обе стороны широкие. Набор гоняет
// параметры вокруг обоих допусков и обеих границ при знаменателе того и
// другого знака.
//
// **Приёмник, которого нет.** Указатель ответа проверяется на ноль, и такой
// прогон в наборе есть.

namespace nfs::math {

void RotateByQuaternionAndOffset(const void* turn, const void* vector,
                                 const void* place, void* result);
void NFS_THISCALL AxisAngleToAffine(void* result, float angle, float axisLead,
                                    float axisAcross, float axisThrough);
bool IntersectSegmentsXZ(const void* first, const void* second, void* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

Twin<0x100> g_block;
Twin<0x80> g_matrix;
Twin<0x100> g_pair;

const float kPlain[] = {0.1f,  -0.3f, 0.35f, 0.7f,  0.75f, -2.5f,
                        1.0f,  -1.0f, 0.5f,  3.0f,  -7.5f, 0.0f,
                        0.9f,  1e-8f, 0.45f, 0.55f, 2.25f, 0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// ------------------------------------------------------------- 0x005CB0B0

int RotateByQuaternionAndOffsetCase() {
    using Fn = void(const void*, const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005cb0b0u);

    // Поворот по 0x00, вектор по 0x10, сдвиг по 0x20. Приёмник: врозь,
    // поверх сдвига и со сдвигом на слово внутрь него.
    const unsigned kPlaces[] = {0x40, 0x20, 0x24};

    int bad = 0;
    char name[80];

    for (unsigned place = 0; place < 3; ++place) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part * 3) % kPlainCount]);
                g_block.Seed(0x10 + part * 4,
                             kPlain[(base + part * 5 + 1) % kPlainCount]);
                g_block.Seed(0x20 + part * 4,
                             kPlain[(base + part * 7 + 2) % kPlainCount]);
            }

            char* const ours = static_cast<char*>(g_block.Ours());
            char* const theirs = static_cast<char*>(g_block.Theirs());
            nfs::math::RotateByQuaternionAndOffset(
                ours, ours + 0x10, ours + 0x20, ours + kPlaces[place]);
            original(theirs, theirs + 0x10, theirs + 0x20,
                     theirs + kPlaces[place]);
            snprintf(name, sizeof name, "RotateByQuaternionAndOffset[%u.%u]",
                     place, base);
            bad += g_block.Compare(name);
        }
    }

    for (unsigned where = 0; where < 11; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
                g_block.Seed(0x10 + part * 4,
                             kPlain[(base + part + 5) % kPlainCount]);
                g_block.Seed(0x20 + part * 4,
                             kPlain[(base + part + 9) % kPlainCount]);
            }
            g_block.Seed((where / 4) * 0x10 + (where % 4) * 4, kValues[base]);

            char* const ours = static_cast<char*>(g_block.Ours());
            char* const theirs = static_cast<char*>(g_block.Theirs());
            nfs::math::RotateByQuaternionAndOffset(ours, ours + 0x10,
                                                   ours + 0x20, ours + 0x40);
            original(theirs, theirs + 0x10, theirs + 0x20, theirs + 0x40);
            snprintf(name, sizeof name,
                     "RotateByQuaternionAndOffset.special[%u.%u]", where, base);
            bad += g_block.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x00494210

int AxisAngleToAffineCase() {
    using Fn = void NFS_THISCALL(void*, float, float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00494210u);

    // Углы: точный ноль, углы, чьё произведение на градус в ноль не уходит,
    // и такие, что уходит.
    const float kAngles[] = {0.0f,   -0.0f, 90.0f,  -45.0f, 180.0f,
                             360.0f, 1.0f,  0.1f,   -0.35f, 1e-30f,
                             1e-40f, 30.0f, 0.75f,  -120.0f};
    const unsigned kAngleCount = sizeof(kAngles) / sizeof(kAngles[0]);

    // Оси: единичные, длинные, короткие и нулевая.
    const float kAxes[][3] = {
        {1.0f, 0.0f, 0.0f},    {0.0f, 1.0f, 0.0f},   {0.0f, 0.0f, 1.0f},
        {0.35f, 0.7f, -0.55f}, {3.0f, -2.5f, 0.9f},  {1e-8f, 1e-8f, 1e-8f},
        {0.0f, 0.0f, 0.0f},    {-1.0f, -1.0f, 1.0f}, {0.1f, 0.25f, 0.45f},
    };
    const unsigned kAxisCount = sizeof(kAxes) / sizeof(kAxes[0]);

    int bad = 0;
    char name[80];

    for (unsigned angle = 0; angle < kAngleCount; ++angle) {
        for (unsigned axis = 0; axis < kAxisCount; ++axis) {
            g_matrix.Fill(0xcd);
            nfs::math::AxisAngleToAffine(g_matrix.Ours(), kAngles[angle],
                                         kAxes[axis][0], kAxes[axis][1],
                                         kAxes[axis][2]);
            original(g_matrix.Theirs(), kAngles[angle], kAxes[axis][0],
                     kAxes[axis][1], kAxes[axis][2]);
            snprintf(name, sizeof name, "AxisAngleToAffine[%u.%u]", angle,
                     axis);
            bad += g_matrix.Compare(name);
        }
    }

    // Особые значения по очереди в углу и в каждой составляющей оси.
    for (unsigned where = 0; where < 4; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            float parts[4] = {45.0f, 0.35f, -0.7f, 0.55f};
            parts[where] = kValues[base];
            g_matrix.Fill(0xcd);
            nfs::math::AxisAngleToAffine(g_matrix.Ours(), parts[0], parts[1],
                                         parts[2], parts[3]);
            original(g_matrix.Theirs(), parts[0], parts[1], parts[2], parts[3]);
            snprintf(name, sizeof name, "AxisAngleToAffine.special[%u.%u]",
                     where, base);
            bad += g_matrix.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x00767280

// Отрезок: две точки по шестнадцать байт, в дело идут первая и третья
// составляющие; вторая переносится в ответ, четвёртая не читается.
void SeedSegment(unsigned at, float lead, float middle, float through,
                 float leadEnd, float middleEnd, float throughEnd) {
    g_pair.Seed(at + 0x00, lead);
    g_pair.Seed(at + 0x04, middle);
    g_pair.Seed(at + 0x08, through);
    g_pair.Seed(at + 0x0c, 7.5f);
    g_pair.Seed(at + 0x10, leadEnd);
    g_pair.Seed(at + 0x14, middleEnd);
    g_pair.Seed(at + 0x18, throughEnd);
    g_pair.Seed(at + 0x1c, -7.5f);
}

int IntersectSegmentsXZCase() {
    using Fn = bool(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00767280u);

    // Пары отрезков: пересекающиеся в середине, у самого конца, чуть за
    // концом (в допуске и вне его), параллельные, совпадающие и вырожденные
    // в точку.
    const float kPairs[][8] = {
        // первый: (нач.x, нач.z, кон.x, кон.z), второй: то же
        {-1.0f, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f},
        {0.0f, 0.0f, 1.0f, 0.0f, 1.00001f, -1.0f, 1.00001f, 1.0f},
        {0.0f, 0.0f, 1.0f, 0.0f, 1.5f, -1.0f, 1.5f, 1.0f},
        {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f},
        {0.0f, 0.0f, 1.0f, 1.0f, 0.5f, 0.5f, 1.5f, 1.5f},
        {0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f},
        {-1.0f, -1.0f, 1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f},
        {0.35f, 0.7f, -0.55f, 0.9f, 0.1f, 0.25f, 0.45f, -0.3f},
        {3.0f, -2.5f, 0.9f, 0.75f, -7.5f, 0.5f, 2.25f, 0.1f},
        // Знаменатель другого знака: те же отрезки, поданные наоборот.
        {0.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 1.0f, 0.0f},
        {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f},
    };
    const unsigned kPairCount = sizeof(kPairs) / sizeof(kPairs[0]);

    int bad = 0;
    char name[80];

    for (unsigned pair = 0; pair < kPairCount; ++pair) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            for (unsigned want = 0; want < 2; ++want) {
                g_pair.Fill(0xcd);
                SeedSegment(0x00, kPairs[pair][0],
                            kPlain[base % kPlainCount], kPairs[pair][1],
                            kPairs[pair][2],
                            kPlain[(base + 4) % kPlainCount],
                            kPairs[pair][3]);
                SeedSegment(0x20, kPairs[pair][4],
                            kPlain[(base + 8) % kPlainCount], kPairs[pair][5],
                            kPairs[pair][6],
                            kPlain[(base + 12) % kPlainCount],
                            kPairs[pair][7]);

                char* const ours = static_cast<char*>(g_pair.Ours());
                char* const theirs = static_cast<char*>(g_pair.Theirs());
                const bool mine = nfs::math::IntersectSegmentsXZ(
                    ours, ours + 0x20, want ? ours + 0x60 : nullptr);
                const bool them = original(theirs, theirs + 0x20,
                                           want ? theirs + 0x60 : nullptr);
                snprintf(name, sizeof name, "IntersectSegmentsXZ[%u.%u.%u]",
                         pair, base, want);
                bad += CompareBool(name, 0, mine, them);
                bad += g_pair.Compare(name);
            }
        }
    }

    // Особые значения по одной координате: восемь мест на два отрезка.
    for (unsigned where = 0; where < 8; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_pair.Fill(0xcd);
            SeedSegment(0x00, -1.0f, 0.35f, 0.0f, 1.0f, 0.7f, 0.0f);
            SeedSegment(0x20, 0.0f, -0.3f, -1.0f, 0.0f, 0.9f, 1.0f);
            const unsigned kSpots[] = {0x00, 0x08, 0x10, 0x18,
                                       0x20, 0x28, 0x30, 0x38};
            g_pair.Seed(kSpots[where], kValues[base]);

            char* const ours = static_cast<char*>(g_pair.Ours());
            char* const theirs = static_cast<char*>(g_pair.Theirs());
            const bool mine =
                nfs::math::IntersectSegmentsXZ(ours, ours + 0x20, ours + 0x60);
            const bool them =
                original(theirs, theirs + 0x20, theirs + 0x60);
            snprintf(name, sizeof name, "IntersectSegmentsXZ.special[%u.%u]",
                     where, base);
            bad += CompareBool(name, 0, mine, them);
            bad += g_pair.Compare(name);
        }
    }

    // Параметр, подведённый вплотную к обоим допускам и обеим границам.
    // Второй отрезок сдвигается по решётке долей единицы от начала первого.
    for (unsigned step = 0; step <= 24; ++step) {
        const float where = -0.1f + static_cast<float>(step) * 0.05f;
        for (unsigned turn = 0; turn < 2; ++turn) {
            g_pair.Fill(0xcd);
            SeedSegment(0x00, 0.0f, 0.35f, 0.0f, 1.0f, 0.7f, 0.0f);
            if (turn == 0) {
                SeedSegment(0x20, where, -0.3f, -1.0f, where, 0.9f, 1.0f);
            } else {
                SeedSegment(0x20, where, -0.3f, 1.0f, where, 0.9f, -1.0f);
            }

            char* const ours = static_cast<char*>(g_pair.Ours());
            char* const theirs = static_cast<char*>(g_pair.Theirs());
            const bool mine =
                nfs::math::IntersectSegmentsXZ(ours, ours + 0x20, ours + 0x60);
            const bool them = original(theirs, theirs + 0x20, theirs + 0x60);
            snprintf(name, sizeof name, "IntersectSegmentsXZ.edge[%u.%u]", step,
                     turn);
            bad += CompareBool(name, 0, mine, them);
            bad += g_pair.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x005cb0b0, "RotateByQuaternionAndOffset",
              RotateByQuaternionAndOffsetCase);
NFS_DIFF_CASE(0x00494210, "AxisAngleToAffine", AxisAngleToAffineCase);
NFS_DIFF_CASE(0x00767280, "IntersectSegmentsXZ", IntersectSegmentsXZCase);
