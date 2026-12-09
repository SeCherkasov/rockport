#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор для src/game/math/curves/curve.cpp — округлённой выборки из таблицы 2^(k/6).
//
// Наружу подмена не зовёт, а оригинал зовёт: округлённый индекс он переводит в
// целое вызовом `_ftol2` по 0x007C4B80. Помощник этот лежит в образе, стенд
// его разрешает, и весь смысл разбора в том, чтобы сверить наш прямой перевод
// с ним — на границах отсечения, на дробной половине и на том, что целым не
// является вовсе.
//
// Что здесь надо проверить нарочно:
//
// **Таблица.** Тридцать семь слов оригинал кладёт в свой кадр непосредственными
// значениями (0x0046D68D и далее), а у нас они записаны десятичными литералами.
// Совпадение это ничем, кроме прогона по всем тридцати семи, не доказывается,
// поэтому индекс идёт сплошь от нуля до конца таблицы и за оба её края.
//
// **Граница округления.** Прибавляется половина по 0x00894594 и отбрасывается
// дробь, так что каждое `k - 0.5` — это точка, где ответ меняется. Решётка
// поэтому идёт с шагом в сотую вокруг каждой такой точки, а не по целым.
//
// **Ответ вне диапазона целого.** Не-число и обе бесконечности дают у обоих
// переводчиков «неопределённое» 0x80000000, и отсечение снизу его съедает.
// Проверяется это тем же набором особых значений, что и всё прочее.

namespace nfs::math {

float TwoPowSixths(float index);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareOne;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::ResetCoprocessor;

int TwoPowSixthsCase() {
    using Fn = float(float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046d680u);

    int bad = 0;
    unsigned label = 0;

    // Сплошь по всей таблице и за оба её края, с шагом в сотую вокруг каждой
    // точки перелома.
    for (int step = -300; step <= 4200; ++step) {
        const float index = static_cast<float>(step) / 100.0f;
        ResetCoprocessor();
        const float ours = nfs::math::TwoPowSixths(index);
        ResetCoprocessor();
        const float theirs = original(index);
        bad += CompareOne("TwoPowSixths", label++, ours, theirs);
    }

    // Ровно на границах округления: k - 0.5 у каждого k таблицы.
    for (int k = -1; k <= 38; ++k) {
        const float index = static_cast<float>(k) - 0.5f;
        ResetCoprocessor();
        const float ours = nfs::math::TwoPowSixths(index);
        ResetCoprocessor();
        const float theirs = original(index);
        bad += CompareOne("TwoPowSixths.edge", label++, ours, theirs);
    }

    for (unsigned value = 0; value < kValueCount; ++value) {
        ResetCoprocessor();
        const float ours = nfs::math::TwoPowSixths(kValues[value]);
        ResetCoprocessor();
        const float theirs = original(kValues[value]);
        bad += CompareOne("TwoPowSixths.special", value, ours, theirs);
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0046d680, "TwoPowSixths", TwoPowSixthsCase);
