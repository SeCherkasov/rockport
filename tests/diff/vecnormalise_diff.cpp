#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор для src/game/math/vectors/vecnormalise.cpp — приведения трёхкомпонентного
// вектора к единичной длине.
//
// Наружу подмена зовёт один адрес, 0x005C5E80, и он лежит в образе: это
// `fld [esp+4]; fsqrt; ret`. Стенд поэтому годится целиком.
//
// Что здесь надо проверить нарочно:
//
// **Округление посреди выражения.** Сумма квадратов считается широкой, а в
// корень уходит узкой — оригинал кладёт её `fstp DWORD PTR [esp+0x8]` на
// 0x0040FECD. На точных двоичных числах этого не слышно по построению, поэтому
// решётка входов десятичная: суммы вида 0.1²+0.3²+0.7² младшим битом и
// отличаются.
//
// **Ветвь нулевой длины.** `test ah,0x44` с `jnp` оставляет на своей ветке
// одно «равно», и не-число уходит в деление. Поэтому нулевой вектор берётся
// отдельным входом, а особые значения кладутся по одной ячейке на прогон —
// иначе два не-числа встретились бы в одном выражении.
//
// **Приёмник поверх источника.** Оригинал перечитывает источник у каждого из
// трёх произведений, уже записав предыдущие слова ответа: `fmul [esi+0x4]` на
// 0x0040FF11 стои́т после `fstp [eax]` на 0x0040FF0D. Совпадение приёмника с
// источником законно, и сдвиг внутрь него ловит то, чего полное совпадение не
// ловит.

namespace nfs::math {

void PublishUnitVector_40feb0(const float* source, float* destination);

}  // namespace nfs::math

namespace {

using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::ResetCoprocessor;
using ::nfs::diff::Twin;

Twin<0x10> g_source;
Twin<0x10> g_result;
Twin<0x20> g_shared;

const float kPlain[] = {0.1f, 0.3f,  0.7f,  0.35f, 1.0f,  2.0f,
                        -1.5f, 3.7f, -0.25f, 0.9f, 4.0f,  -0.75f,
                        0.0f, 1e-20f, 1e20f, 0.5f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

void SeedVector(Twin<0x10>& block, unsigned base) {
    block.Fill(0xcd);
    for (unsigned cell = 0; cell < 3; ++cell) {
        block.Seed(cell * 4, kPlain[(base + cell * 5) % kPlainCount]);
    }
}

const float* AsSource(void* block) { return static_cast<const float*>(block); }
float* AsResult(void* block) { return static_cast<float*>(block); }

int VecNormaliseCase() {
    using Fn = void(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0040feb0u);

    int bad = 0;
    char name[80];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        SeedVector(g_source, base);
        g_result.Fill(0x3c);
        ResetCoprocessor();
        nfs::math::PublishUnitVector_40feb0(AsSource(g_source.Ours()),
                                            AsResult(g_result.Ours()));
        ResetCoprocessor();
        original(g_source.Theirs(), g_result.Theirs());
        snprintf(name, sizeof name, "PublishUnitVector[%u]", base);
        bad += g_result.Compare(name);
        bad += g_source.Compare(name);
    }

    // Вектор ровно нулевой длины — та самая ветвь, которую сторожит маска 0x44.
    {
        g_source.Fill(0xcd);
        g_source.Seed(0x0, 0.0f);
        g_source.Seed(0x4, 0.0f);
        g_source.Seed(0x8, 0.0f);
        g_result.Fill(0x3c);
        ResetCoprocessor();
        nfs::math::PublishUnitVector_40feb0(AsSource(g_source.Ours()),
                                            AsResult(g_result.Ours()));
        ResetCoprocessor();
        original(g_source.Theirs(), g_result.Theirs());
        bad += g_result.Compare("PublishUnitVector.zero");
        bad += g_source.Compare("PublishUnitVector.zero");
    }

    // Особые значения по одной ячейке на прогон, полным набором.
    for (unsigned cell = 0; cell < 3; ++cell) {
        for (unsigned value = 0; value < kValueCount; ++value) {
            SeedVector(g_source, value % kPlainCount);
            g_source.Seed(cell * 4, kValues[value]);
            g_result.Fill(0x3c);
            ResetCoprocessor();
            nfs::math::PublishUnitVector_40feb0(AsSource(g_source.Ours()),
                                                AsResult(g_result.Ours()));
            ResetCoprocessor();
            original(g_source.Theirs(), g_result.Theirs());
            snprintf(name, sizeof name, "PublishUnitVector.special[%u.%u]",
                     cell, value);
            bad += g_result.Compare(name);
            bad += g_source.Compare(name);
        }
    }

    // Приёмник поверх источника и со сдвигом внутрь него.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned shift = 0; shift < 3; ++shift) {
            g_shared.Fill(0xcd);
            for (unsigned cell = 0; cell < 8; ++cell) {
                g_shared.Seed(cell * 4,
                              kPlain[(base + cell * 5) % kPlainCount]);
            }
            const unsigned offset = shift * 4;
            ResetCoprocessor();
            nfs::math::PublishUnitVector_40feb0(
                AsSource(g_shared.Ours()),
                AsResult(static_cast<char*>(g_shared.Ours()) + offset));
            ResetCoprocessor();
            original(g_shared.Theirs(),
                     static_cast<char*>(g_shared.Theirs()) + offset);
            snprintf(name, sizeof name, "PublishUnitVector.over[%u.%u]", base,
                     shift);
            bad += g_shared.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0040feb0, "PublishUnitVector", VecNormaliseCase);
