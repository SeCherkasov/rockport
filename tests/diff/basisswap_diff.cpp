#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор для src/game/math/matrices/basisswap.cpp — смены базиса на матрице четыре на
// четыре, стоящей в образе по двум адресам байт в байт.
//
// Наружу подмена не зовёт. Из образа берётся минус единица по 0x00890DA8.
//
// Что здесь надо проверить нарочно:
//
// **Два вида переноса слова.** Семь ячеек оригинал переносит `mov`, девять —
// через стек сопроцессора, и шесть из этих девяти без всякой арифметики
// (`fld [eax+0x1c]` на 0x0047B9FA и пять таких же). Для числа разницы нет,
// для сигнального не-числа есть: загрузка гасит его в тихое. Поэтому набор
// особых значений здесь берётся полный, вместе с сигнальным, и кладётся по
// одной ячейке на прогон — иначе два не-числа встретились бы в одном
// выражении, а там ответ выбирает не наш исходник.
//
// **Приёмник поверх источника.** Оригинал вычитывает все шестнадцать слов в
// свой кадр (восемьдесят байт стека на шестьдесят четыре байта матрицы) и
// только потом пишет первое слово ответа — с 0x0047BA99. Поэтому приёмник
// законно совпадает с источником и законно сдвигается внутрь него; сдвиг
// здесь ловит то, чего полное совпадение не ловит.
//
// **Обе копии.** Триста шестьдесят пять байт лежат по 0x0047B9F0 и по
// 0x0047BB60, и утверждение «байт в байт» проверяется тем, что одна наша
// подмена сходится с обеими.

namespace nfs::math {

struct Matrix44 {
    float m[16];
};

void SwapBasis(const Matrix44* source, Matrix44* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::ResetCoprocessor;
using ::nfs::diff::Twin;

using ::nfs::math::Matrix44;

Twin<0x40> g_source;
Twin<0x40> g_result;
Twin<0x80> g_shared;

const float kPlain[] = {0.1f,  0.35f, 0.7f,  1.0f,  1.5f, 2.0f,
                        2.5f,  3.7f,  -0.3f, -1.0f, 0.0f, 0.75f,
                        -2.5f, 0.9f,  4.0f,  0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

void SeedMatrix(Twin<0x40>& block, unsigned base) {
    block.Fill(0xcd);
    for (unsigned cell = 0; cell < 16; ++cell) {
        block.Seed(cell * 4, kPlain[(base + cell * 5) % kPlainCount]);
    }
}

Matrix44* AsMatrix(void* block) { return static_cast<Matrix44*>(block); }

int RunAt(unsigned address) {
    using Fn = void(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    char name[80];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        SeedMatrix(g_source, base);
        g_result.Fill(0x3c);
        ResetCoprocessor();
        nfs::math::SwapBasis(AsMatrix(g_source.Ours()),
                             AsMatrix(g_result.Ours()));
        ResetCoprocessor();
        original(g_source.Theirs(), g_result.Theirs());
        snprintf(name, sizeof name, "SwapBasis[%u]", base);
        bad += g_result.Compare(name);
        bad += g_source.Compare(name);
    }

    // Особые значения по одной ячейке на прогон, полным набором: сигнальное
    // не-число здесь и есть вопрос.
    for (unsigned cell = 0; cell < 16; ++cell) {
        for (unsigned value = 0; value < kValueCount; ++value) {
            SeedMatrix(g_source, value % kPlainCount);
            g_source.Seed(cell * 4, kValues[value]);
            g_result.Fill(0x3c);
            ResetCoprocessor();
            nfs::math::SwapBasis(AsMatrix(g_source.Ours()),
                                 AsMatrix(g_result.Ours()));
            ResetCoprocessor();
            original(g_source.Theirs(), g_result.Theirs());
            snprintf(name, sizeof name, "SwapBasis.special[%u.%u]", cell,
                     value);
            bad += g_result.Compare(name);
            bad += g_source.Compare(name);
        }
    }

    // Приёмник поверх источника и со сдвигом внутрь него.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned shift = 0; shift < 4; ++shift) {
            g_shared.Fill(0xcd);
            for (unsigned cell = 0; cell < 32; ++cell) {
                g_shared.Seed(cell * 4,
                              kPlain[(base + cell * 5) % kPlainCount]);
            }
            const unsigned offset = shift * 4;
            ResetCoprocessor();
            nfs::math::SwapBasis(
                AsMatrix(g_shared.Ours()),
                AsMatrix(static_cast<char*>(g_shared.Ours()) + offset));
            ResetCoprocessor();
            original(g_shared.Theirs(),
                     static_cast<char*>(g_shared.Theirs()) + offset);
            snprintf(name, sizeof name, "SwapBasis.over[%u.%u]", base, shift);
            bad += g_shared.Compare(name);
        }
    }
    return bad;
}

int SwapBasisCase() { return RunAt(0x0047b9f0u); }
int SwapBasisTwinCase() { return RunAt(0x0047bb60u); }

}  // namespace

NFS_DIFF_CASE(0x0047b9f0, "SwapBasis", SwapBasisCase);
NFS_DIFF_CASE(0x0047bb60, "SwapBasis.twin", SwapBasisTwinCase);
