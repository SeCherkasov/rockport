#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор двух перемножений четыре на четыре: 0x005B6A30 и 0x005C6EC0.
//
// Обе считают одно и то же произведение с разных концов — у первой второй
// сомножитель проносится через первый, у второй наоборот, — и обе собирают
// каждую из шестнадцати ячеек четырьмя произведениями на стеке сопроцессора,
// округляя один раз при записи. Порядок слагаемых у ячеек разный, и порядок
// сомножителей внутри произведения тоже; поэтому в подменах все шестнадцать
// выписаны поимённо, а не свёрнуты в цикл. Проверять это можно только
// неудобными числами: на степенях двойки любой порядок даёт тот же бит.
//
// Наложение у двух функций устроено по-разному, и это главное, что здесь
// сверяется. Первая всегда собирает ячейки в свой кадр и копирует их в ответ
// `rep movsd` последней инструкцией (0x005B6C62), так что приёмник вправе
// лежать где угодно. Вторая сравнивает приёмник с обоими источниками
// указателем — не перекрытием — и пишет прямо в него, когда он не равен ни
// одному; значит приёмник, который лишь частично налегает на источник, она
// портит, и обязана портить одинаково с оригиналом.

namespace nfs::math {
void MultiplyMatrices(void* result, const void* first, const void* second);
void MultiplyMatricesForward(const void* first, const void* second,
                             void* result);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using BackFn = void(void*, const void*, const void*);
using ForwardFn = void(const void*, const void*, void*);

// Арена на три матрицы с запасом: 0x00 первый источник, 0x40 второй, 0x80
// приёмник, и хвост до 0x100 — чтобы промах за конец было куда записать и
// видно в сравнении.
Twin<0x100> g_arena;

// Числа, у которых младший бит суммы зависит от порядка слагаемых. Круглых
// здесь нет намеренно.
const float kPlain[] = {0.1f,   -0.35f, 0.7f,  1.3f,  -2.9f, 0.05f,
                        7.1f,   -0.7f,  0.25f, 3.3f,  -1.1f, 0.9f,
                        -0.15f, 11.7f,  0.45f, -5.3f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

void SeedMatrices(unsigned turn) {
    for (unsigned cell = 0; cell < 16; ++cell) {
        g_arena.Seed(0x00 + cell * 4, kPlain[(turn + cell) % kPlainCount]);
        g_arena.Seed(0x40 + cell * 4,
                     kPlain[(turn * 5 + cell * 3 + 1) % kPlainCount]);
    }
}

int RunBack(const char* what, unsigned label, unsigned resultOffset) {
    char name[64];
    snprintf(name, sizeof(name), "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::MultiplyMatrices(
        static_cast<char*>(g_arena.Ours()) + resultOffset,
        static_cast<char*>(g_arena.Ours()) + 0x00,
        static_cast<char*>(g_arena.Ours()) + 0x40);
    ResetCoprocessor();
    nfs::OriginalAt<BackFn>(0x005b6a30u)(
        static_cast<char*>(g_arena.Theirs()) + resultOffset,
        static_cast<char*>(g_arena.Theirs()) + 0x00,
        static_cast<char*>(g_arena.Theirs()) + 0x40);
    return g_arena.Compare(name);
}

int RunForward(const char* what, unsigned label, unsigned resultOffset) {
    char name[64];
    snprintf(name, sizeof(name), "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::MultiplyMatricesForward(
        static_cast<char*>(g_arena.Ours()) + 0x00,
        static_cast<char*>(g_arena.Ours()) + 0x40,
        static_cast<char*>(g_arena.Ours()) + resultOffset);
    ResetCoprocessor();
    nfs::OriginalAt<ForwardFn>(0x005c6ec0u)(
        static_cast<char*>(g_arena.Theirs()) + 0x00,
        static_cast<char*>(g_arena.Theirs()) + 0x40,
        static_cast<char*>(g_arena.Theirs()) + resultOffset);
    return g_arena.Compare(name);
}

// Приёмники: врозь, поверх каждого из источников и со сдвигом внутрь первого.
// Сдвиг — то место, где две функции обязаны разойтись между собой: у первой
// ответ собран в кадре, у второй пишется на ходу.
const unsigned kResultOffsets[] = {0x80, 0x00, 0x40, 0x04, 0x08, 0x3c, 0x44};
const unsigned kResultCount = sizeof(kResultOffsets) / sizeof(kResultOffsets[0]);

int MatrixMultiplyCase(bool forward) {
    int bad = 0;
    unsigned label = 0;

    for (unsigned turn = 0; turn < kPlainCount; ++turn) {
        for (unsigned r = 0; r < kResultCount; ++r) {
            g_arena.Fill(0xa5);
            SeedMatrices(turn);
            bad += forward ? RunForward("решётка", label++, kResultOffsets[r])
                           : RunBack("решётка", label++, kResultOffsets[r]);
        }
    }

    // Особое значение по одному в каждой из тридцати двух ячеек источников.
    // По одному, а не по нескольку: два не-числа в одной цепочке решает не
    // выражение, а x87, и вопрос теряет смысл (см. kQuietValues в twin.h).
    for (unsigned cell = 0; cell < 32; ++cell) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            g_arena.Fill(0xa5);
            SeedMatrices(3);
            g_arena.Seed(cell * 4, kValues[v]);
            bad += forward ? RunForward("особое врозь", label++, 0x80)
                           : RunBack("особое врозь", label++, 0x80);

            g_arena.Fill(0xa5);
            SeedMatrices(3);
            g_arena.Seed(cell * 4, kValues[v]);
            bad += forward ? RunForward("особое поверх", label++, 0x00)
                           : RunBack("особое поверх", label++, 0x00);
        }
    }

    return bad;
}

int MultiplyMatricesCase() { return MatrixMultiplyCase(false); }
int MultiplyMatricesForwardCase() { return MatrixMultiplyCase(true); }

}  // namespace

NFS_DIFF_CASE(0x005b6a30, "MultiplyMatrices", MultiplyMatricesCase);
NFS_DIFF_CASE(0x005c6ec0, "MultiplyMatricesForward", MultiplyMatricesForwardCase);
