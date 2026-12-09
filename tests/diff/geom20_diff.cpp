#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom20.cpp — трёх подмен двадцатой полосы: обхода
// четырёх рёбер четырёхугольника, разброса четырёх углов вокруг середины и
// засева двух счётных блоков из записи, до которой идут два разыменования.
//
// Наружу полоса не зовёт вовсе. Из образа берутся минус единица по
// 0x00890DA8, ноль по 0x00890968, единица по 0x0089096C, две в тридцать
// второй по 0x00891214, тысячная по 0x00890D60 и четыре множителя режима по
// 0x0089642C, 0x0089644C, 0x00896434 и 0x00896438.
//
// Что здесь надо проверить нарочно:
//
// **Полярность обхода рёбер.** Все шесть сравнений стоя́т маской 0x41. У
// первого (0x00722577) отказ идёт по `je`, у второго (0x0072258E) по `jne`, у
// остальных снова по `je`. Порог «больше нуля» не-число не проходит, а вот
// сравнение с накопленным записано отрицанием — `!(best > edge)`, — и туда
// не-число, наоборот, попадает. Обе стороны проверяются углом и точкой, в
// которых стои́т не-число.
//
// **Ранний выход первого ребра.** Проверка на положительность вложена в
// проверку «накопленное не больше», а у трёх следующих рёбер стои́т отдельно.
// Ловится это углом, у которого первое ребро даёт минус единицу ровно.
//
// **Три угла против четырёх.** Байт по 0x09 решает, смотреть ли четвёртое
// ребро; в наборе стоя́т и четыре, и три, и посторонние значения.
//
// **Наложение приёмника на источник у разброса углов.** Каждый из четырёх
// блоков вычитывает все четыре составляющие середины прежде первой своей
// записи, и записи внутри блока идут не по порядку: четвёртая первой, а у
// последнего блока первая обгоняет её. Приёмник, лежащий поверх середины или
// со сдвигом внутрь неё, — единственное, что эту разницу показывает.
//
// **Округление у порога шага.** Оба порога сравнивают ШИРОКОЕ значение
// (`fst`, не `fstp`, на 0x004BC1CB и 0x004BC22F), а в память кладут
// округлённое. Ловится это шагом, который в широком виде порог проходит, а в
// округлённом ему ровно равен.

namespace nfs::math {

float NFS_THISCALL LargestEdgeCrossXY(const void* self, const void* point);
void SpreadFourCorners(const void* centre, const void* first,
                       const void* second, void* lessDifference, void* lessSum,
                       void* plusSum, void* plusDifference);
void NFS_THISCALL SeedTwoCounterBlocks(void* self);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareWords;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

Twin<0x100> g_shape;
Twin<0x10> g_point;
Twin<0x200> g_block;
Twin<0x200> g_self;
Twin<0x40> g_link;
Twin<0x100> g_holder;
Twin<0x100> g_counts;

const float kPlain[] = {0.1f,  -0.3f, 0.35f, 0.7f,   0.75f, -2.5f,
                        1.0f,  -1.0f, 0.5f,  3.0f,   -7.5f, 0.0f,
                        0.9f,  1e-8f, 0.45f, 0.55f,  2.25f, 0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// Ответ снимается во всю ширину регистра: обход отдаёт то, что осталось в
// st(0), и лишнее сужение с нашей стороны при узком сравнении не видно.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return CompareWords(label, &ours, &theirs, 10);
}

// ------------------------------------------------------------- 0x00722540

int LargestEdgeCrossXYCase() {
    using Wide = long double NFS_THISCALL(const void*, const void*);
    Wide* const original = nfs::OriginalAt<Wide>(0x00722540u);
    Wide* const mine = reinterpret_cast<Wide*>(&nfs::math::LargestEdgeCrossXY);

    const unsigned char kCorners[] = {4, 3, 0, 5};

    int bad = 0;
    unsigned label = 0;

    for (unsigned shape = 0; shape < 4; ++shape) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            for (unsigned turn = 0; turn < 4; ++turn) {
                g_shape.Fill(0xcd);
                g_shape.SeedByte(0x09, kCorners[shape]);
                for (unsigned corner = 0; corner < 4; ++corner) {
                    g_shape.Seed(0x30 + corner * 0x10,
                                 kPlain[(base + corner * 2) % kPlainCount]);
                    g_shape.Seed(0x34 + corner * 0x10,
                                 kPlain[(base + corner * 2 + 1) % kPlainCount]);
                }
                g_point.Fill(0xcd);
                g_point.Seed(0x00, kPlain[(base + turn) % kPlainCount]);
                g_point.Seed(0x04, kPlain[(base + turn * 3 + 1) % kPlainCount]);

                bad += CompareWide("LargestEdgeCrossXY", label++,
                                   mine(g_shape.Ours(), g_point.Ours()),
                                   original(g_shape.Theirs(),
                                            g_point.Theirs()));
                bad += g_shape.Compare("LargestEdgeCrossXY");
                bad += g_point.Compare("LargestEdgeCrossXY");
            }
        }
    }

    // Особые значения по одному на прогон: в каждой из восьми координат угла
    // и в обеих координатах точки.
    for (unsigned where = 0; where < 10; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_shape.Fill(0xcd);
            g_shape.SeedByte(0x09, 4);
            for (unsigned corner = 0; corner < 4; ++corner) {
                g_shape.Seed(0x30 + corner * 0x10,
                             kPlain[(base + corner) % kPlainCount]);
                g_shape.Seed(0x34 + corner * 0x10,
                             kPlain[(base + corner + 4) % kPlainCount]);
            }
            g_point.Fill(0xcd);
            g_point.Seed(0x00, kPlain[base % kPlainCount]);
            g_point.Seed(0x04, kPlain[(base + 2) % kPlainCount]);

            if (where < 8) {
                g_shape.Seed(0x30 + (where / 2) * 0x10 + (where % 2) * 4,
                             kValues[base]);
            } else {
                g_point.Seed((where - 8) * 4, kValues[base]);
            }

            bad += CompareWide("LargestEdgeCrossXY.special", label++,
                               mine(g_shape.Ours(), g_point.Ours()),
                               original(g_shape.Theirs(), g_point.Theirs()));
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x004FE220

int SpreadFourCornersCase() {
    using Fn = void(const void*, const void*, const void*, void*, void*, void*,
                    void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004fe220u);

    // Середина по 0x00, пара по 0x10 и 0x20. Приёмники: врозь, поверх входов,
    // со сдвигом внутрь них и все четыре в одно место.
    const unsigned kPlaces[4][4] = {
        {0x40, 0x50, 0x60, 0x70},
        {0x00, 0x10, 0x20, 0x40},
        {0x04, 0x14, 0x24, 0x44},
        {0x40, 0x40, 0x40, 0x40},
    };

    int bad = 0;
    char name[80];

    for (unsigned place = 0; place < 4; ++place) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
                g_block.Seed(0x10 + part * 4,
                             kPlain[(base + part * 3 + 1) % kPlainCount]);
                g_block.Seed(0x20 + part * 4,
                             kPlain[(base + part * 5 + 2) % kPlainCount]);
            }

            char* const ours = static_cast<char*>(g_block.Ours());
            char* const theirs = static_cast<char*>(g_block.Theirs());
            nfs::math::SpreadFourCorners(
                ours, ours + 0x10, ours + 0x20, ours + kPlaces[place][0],
                ours + kPlaces[place][1], ours + kPlaces[place][2],
                ours + kPlaces[place][3]);
            original(theirs, theirs + 0x10, theirs + 0x20,
                     theirs + kPlaces[place][0], theirs + kPlaces[place][1],
                     theirs + kPlaces[place][2], theirs + kPlaces[place][3]);
            snprintf(name, sizeof name, "SpreadFourCorners[%u.%u]", place,
                     base);
            bad += g_block.Compare(name);
        }
    }

    for (unsigned where = 0; where < 12; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
                g_block.Seed(0x10 + part * 4,
                             kPlain[(base + part + 3) % kPlainCount]);
                g_block.Seed(0x20 + part * 4,
                             kPlain[(base + part + 7) % kPlainCount]);
            }
            g_block.Seed((where / 4) * 0x10 + (where % 4) * 4, kValues[base]);

            char* const ours = static_cast<char*>(g_block.Ours());
            char* const theirs = static_cast<char*>(g_block.Theirs());
            nfs::math::SpreadFourCorners(ours, ours + 0x10, ours + 0x20,
                                         ours + 0x40, ours + 0x50,
                                         ours + 0x60, ours + 0x70);
            original(theirs, theirs + 0x10, theirs + 0x20, theirs + 0x40,
                     theirs + 0x50, theirs + 0x60, theirs + 0x70);
            snprintf(name, sizeof name, "SpreadFourCorners.special[%u.%u]",
                     where, base);
            bad += g_block.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x004BC150

int SeedTwoCounterBlocksCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004bc150u);

    // Счётчики: и обычные, и такие, у которых знаковый разбор `fild` уводит в
    // минус, и такие, что за двадцать четыре бита не помещаются.
    const int kCounts[] = {0,          1,         2,        17,
                           1000,       0x00ffffff, 0x01000001, 0x7fffffff,
                           -1,         -1000,     static_cast<int>(0x80000000),
                           static_cast<int>(0xfffffff0)};
    const unsigned kCountCount = sizeof(kCounts) / sizeof(kCounts[0]);

    // Шаги: ноль и отрицательные уводят в подстановку сотой, а 10 и 10000 —
    // те места, где широкое произведение и округлённое расходятся.
    const int kSteps[] = {0, 1, -1, 10, 1000, 10000, 0x00ffffff, -0x7fffffff};
    const unsigned kStepCount = sizeof(kSteps) / sizeof(kSteps[0]);

    int bad = 0;
    char name[80];

    for (int mode = -2; mode <= 9; ++mode) {
        for (unsigned count = 0; count < kCountCount; ++count) {
            for (unsigned step = 0; step < kStepCount; ++step) {
                g_holder.Fill(0x5a);
                g_counts.Fill(0x5a);
                g_holder.SeedWord(0x8c, static_cast<unsigned>(mode));
                g_counts.SeedWord(0x18, static_cast<unsigned>(kCounts[count]));
                g_counts.SeedWord(0x1c,
                                  static_cast<unsigned>(
                                      kCounts[(count + 3) % kCountCount]));
                g_counts.SeedWord(0x28, static_cast<unsigned>(kSteps[step]));
                g_counts.SeedWord(0x54,
                                  static_cast<unsigned>(
                                      kSteps[(step + 2) % kStepCount]));

                g_link.Fill(0xcd);
                g_link.SeedPointer(0x30, g_holder);
                g_link.SeedPointer(0x08, g_counts);

                g_self.Fill(0xcd);
                g_self.SeedPointer(0x28, g_link);
                g_self.SeedPointer(0x34, g_link);

                nfs::math::SeedTwoCounterBlocks(g_self.Ours());
                original(g_self.Theirs());
                snprintf(name, sizeof name, "SeedTwoCounterBlocks[%d.%u.%u]",
                         mode, count, step);
                bad += g_self.Compare(name);
                bad += g_link.Compare(name);
                bad += g_holder.Compare(name);
                bad += g_counts.Compare(name);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00722540, "LargestEdgeCrossXY", LargestEdgeCrossXYCase);
NFS_DIFF_CASE(0x004fe220, "SpreadFourCorners", SpreadFourCornersCase);
NFS_DIFF_CASE(0x004bc150, "SeedTwoCounterBlocks", SeedTwoCounterBlocksCase);
