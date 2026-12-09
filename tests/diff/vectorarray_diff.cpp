#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00493010 — прогон записей по четыре слова через матрицу объекта.
//
// Проверять надо три вещи, и все три — ветвление, а не арифметика.
//
// Первое: шаг, равный нулю, значит шестнадцать байт, и это отдельная ветка у
// каждого из двух шагов. Второе: счётчик ноль возвращается сразу, а всякий
// другой считается вниз — отрицательный ушёл бы в разнос, и потому его здесь
// нет. Третье и главное: цикла два, и выбирает между ними равенство адресов
// чтения и записи. Совпали — все четыре ответа считаются прежде, чем записан
// первый; не совпали — каждый пишется по мере готовности. Порядок слагаемых у
// двух циклов разный, поэтому на неудобных числах они дают разный младший бит,
// и подставить один цикл вместо двух нельзя.
//
// Отсюда набор приёмников: врозь, в тот же адрес и со сдвигом внутрь
// источника. Сдвиг — это второй цикл при налегающих записях, то есть ровно то
// место, где оригинал читает уже переписанное.

namespace nfs::math {
void NFS_THISCALL TransformVectorArray(const void* self, int count,
                                       const void* source, int sourceStride,
                                       void* destination,
                                       int destinationStride);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(const void*, int, const void*, int, void*, int);

// 0x00 матрица объекта, 0x40 источник, 0x100 приёмник врозь, дальше запас под
// промах за конец.
Twin<0x200> g_arena;

const float kPlain[] = {0.1f,  -0.35f, 0.7f,  1.3f,  -2.9f, 0.05f,
                        7.1f,  -0.7f,  0.25f, 3.3f,  -1.1f, 0.9f,
                        -0.15f, 11.7f, 0.45f, -5.3f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

void SeedAll(unsigned turn) {
    for (unsigned cell = 0; cell < 16; ++cell) {
        g_arena.Seed(0x00 + cell * 4, kPlain[(turn + cell) % kPlainCount]);
    }
    // Шесть записей подряд: хватает и на счётчик четыре с шагом тридцать два.
    for (unsigned word = 0; word < 48; ++word) {
        g_arena.Seed(0x40 + word * 4,
                     kPlain[(turn * 7 + word * 5 + 2) % kPlainCount]);
    }
}

int Run(const char* what, unsigned label, int count, unsigned sourceOffset,
        int sourceStride, unsigned destinationOffset, int destinationStride) {
    char name[80];
    snprintf(name, sizeof(name), "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::TransformVectorArray(
        g_arena.Ours(), count,
        static_cast<char*>(g_arena.Ours()) + sourceOffset, sourceStride,
        static_cast<char*>(g_arena.Ours()) + destinationOffset,
        destinationStride);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x00493010u)(
        g_arena.Theirs(), count,
        static_cast<char*>(g_arena.Theirs()) + sourceOffset, sourceStride,
        static_cast<char*>(g_arena.Theirs()) + destinationOffset,
        destinationStride);
    return g_arena.Compare(name);
}

struct Shape {
    const char* name;
    int count;
    unsigned sourceOffset;
    int sourceStride;
    unsigned destinationOffset;
    int destinationStride;
};

const Shape kShapes[] = {
    {"счётчик ноль", 0, 0x40, 0, 0x100, 0},
    {"одна запись врозь", 1, 0x40, 0, 0x100, 0},
    {"четыре врозь", 4, 0x40, 0, 0x100, 0},
    {"четыре на месте", 4, 0x40, 0, 0x40, 0},
    {"одна на месте", 1, 0x40, 0, 0x40, 0},
    {"шаг явный", 4, 0x40, 0x10, 0x100, 0x10},
    {"шаг с зазором", 3, 0x40, 0x20, 0x100, 0x20},
    {"шаг у чтения свой", 3, 0x40, 0x20, 0x100, 0x10},
    {"шаг у записи свой", 3, 0x40, 0x10, 0x100, 0x20},
    // Записи налегают друг на друга: шаг меньше самой записи.
    {"шаг короче записи", 4, 0x40, 0x0c, 0x100, 0x0c},
    // Приёмник сдвинут внутрь источника: второй цикл читает переписанное.
    {"приёмник на слово вперёд", 4, 0x40, 0x10, 0x44, 0x10},
    {"приёмник на слово назад", 4, 0x44, 0x10, 0x40, 0x10},
    {"приёмник на запись вперёд", 4, 0x40, 0x10, 0x50, 0x10},
    {"приёмник на запись назад", 4, 0x50, 0x10, 0x40, 0x10},
    // Шаги идут вспять: оригинал складывает знаковое.
    {"шаг вспять", 3, 0x80, -0x10, 0x140, -0x10},
};
const unsigned kShapeCount = sizeof(kShapes) / sizeof(kShapes[0]);

int TransformVectorArrayCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned turn = 0; turn < kPlainCount; ++turn) {
        for (unsigned s = 0; s < kShapeCount; ++s) {
            const Shape& sh = kShapes[s];
            g_arena.Fill(0xa5);
            SeedAll(turn);
            bad += Run(sh.name, label++, sh.count, sh.sourceOffset,
                       sh.sourceStride, sh.destinationOffset,
                       sh.destinationStride);
        }
    }

    // Особое значение по одному в каждой ячейке матрицы и в каждом слове двух
    // первых записей. По одному: два не-числа в цепочке решает x87, а не наше
    // выражение.
    for (unsigned cell = 0; cell < 24; ++cell) {
        const unsigned offset = cell < 16 ? cell * 4 : 0x40 + (cell - 16) * 4;
        for (unsigned v = 0; v < kValueCount; ++v) {
            g_arena.Fill(0xa5);
            SeedAll(5);
            g_arena.Seed(offset, kValues[v]);
            bad += Run("особое врозь", label++, 2, 0x40, 0, 0x100, 0);

            g_arena.Fill(0xa5);
            SeedAll(5);
            g_arena.Seed(offset, kValues[v]);
            bad += Run("особое на месте", label++, 2, 0x40, 0, 0x40, 0);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00493010, "TransformVectorArray", TransformVectorArrayCase);
