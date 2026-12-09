#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x0076F010 — времени наибольшего сближения двух точек, идущих
// каждая своим шагом.
//
// Наружу тело зовёт один адрес, 0x0040FE20, и он лежит в образе, так что
// стенд годится целиком: обе стороны зовут одну и ту же нормализацию.
//
// Аргументов пять, и четыре из них приходят регистрами (ecx, esi, eax, edx),
// а пятый — единственное стековое слово, приёмник скорости сближения. Такой
// подписи в C++ нет, поэтому обе стороны зовутся через одинаковые голые
// переходники; наша подмена и сама переходник, так что вызов у них одной
// формы. Оригинал кончается голым `ret`, значит стековое слово снимает
// вызывающий, и оба переходника снимают его сами.
//
// Проверять надо четыре разные вещи, и наборы данных у них разные.
//
// **Порог.** `fcom ds:0x891218` с маской 0x5 и `jp` на 0x0076F107 оставляет
// на прямом пути одно «меньше»: только квадрат сноса, строго меньший 1e-4,
// отвечает тройкой из 0x008B5A90. «Равно» уходит в деление вместе с
// «больше» и с не-числом. Поэтому в наборе стоя́т три соседних сноса —
// 0.0099, 0.01 и 0.0101, — у которых квадрат ложится под порог, ровно на
// него и над ним.
//
// **Не-число.** Оно обязано попадать в деление, а не в тройку, и обязано
// попадать туда по каждому из двенадцати входных слов порознь: два не-числа
// в одном выражении выбирает сам сопроцессор, и вопрос теряет смысл. Поэтому
// особые значения кладутся по одной ячейке на прогон.
//
// **Округление.** Шесть разностей оригинал кладёт в узкие слоты и дальше
// читает только оттуда (0x0076F034..0x0076F0A8), а квадрат сноса, проекция и
// частное остаются во всю ширину. Промах в любом слышен лишь на числах, у
// которых младший бит решает исход, — отсюда решётка десятичных долей, а не
// одни степени двойки.
//
// **Ширина ответа.** Последнее, что делает оригинал, — `fmulp st(1),st`, и в
// st(0) остаётся неокруглённое произведение. Сузив ответ до `float`, стенд
// округлил бы обе стороны одинаково и промолчал, поэтому сравнение идёт по
// десяти значащим байтам `long double`.
//
// **Приёмник внутри источника.** Тело вычитывает все четыре тройки в свой
// кадр прежде, чем написать скорость сближения (`fstp [ecx]` на 0x0076F0E0
// стои́т после последнего чтения), так что приёмник вправе лежать поверх
// любого входного слова. Последним набором он кладётся внутрь второй точки.

namespace nfs::math {

long double TimeToClosestApproach(const float* here, const float* there,
                                  const float* hereStep,
                                  const float* thereStep, float* closing);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareWideOne;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kSignallingNaN;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::ResetCoprocessor;

// Первая точка в ecx, вторая в esi, первый шаг в eax, второй в edx, приёмник
// на стеке. ebx держит адрес цели и возвращается на место; esi кладётся
// потому, что он здесь аргумент, а оригинал его сохраняет сам.
__attribute__((naked)) long double CallOriginal(
    [[maybe_unused]] const float* here, [[maybe_unused]] const float* there,
    [[maybe_unused]] const float* hereStep,
    [[maybe_unused]] const float* thereStep,
    [[maybe_unused]] float* closing) {
    // Операндов у этого asm нет, поэтому знак процента одинарный.
    __asm__ volatile("push %esi\n\t"
                     "push %ebx\n\t"
                     "mov 0xc(%esp), %ecx\n\t"
                     "mov 0x10(%esp), %esi\n\t"
                     "mov 0x14(%esp), %eax\n\t"
                     "mov 0x18(%esp), %edx\n\t"
                     "mov $0x76f010, %ebx\n\t"
                     "push 0x1c(%esp)\n\t"
                     "call *%ebx\n\t"
                     "lea 0x4(%esp), %esp\n\t"
                     "pop %ebx\n\t"
                     "pop %esi\n\t"
                     "ret");
    __builtin_unreachable();
}

__attribute__((naked)) long double CallOurs(
    [[maybe_unused]] const float* here, [[maybe_unused]] const float* there,
    [[maybe_unused]] const float* hereStep,
    [[maybe_unused]] const float* thereStep,
    [[maybe_unused]] float* closing) {
    __asm__ volatile("push %%esi\n\t"
                     "push %%ebx\n\t"
                     "mov 0xc(%%esp), %%ecx\n\t"
                     "mov 0x10(%%esp), %%esi\n\t"
                     "mov 0x14(%%esp), %%eax\n\t"
                     "mov 0x18(%%esp), %%edx\n\t"
                     "mov %0, %%ebx\n\t"
                     "push 0x1c(%%esp)\n\t"
                     "call *%%ebx\n\t"
                     "lea 0x4(%%esp), %%esp\n\t"
                     "pop %%ebx\n\t"
                     "pop %%esi\n\t"
                     "ret" ::"i"(&nfs::math::TimeToClosestApproach));
    __builtin_unreachable();
}

struct Pair {
    float here[3];
    float there[3];
    float hereStep[3];
    float thereStep[3];
};

struct Named {
    const char* what;
    Pair p;
};

const Named kNamed[] = {
    {"встречные",
     {{0.0f, 0.0f, 0.0f}, {10.0f, 0.0f, 0.0f},
      {1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}}},
    {"догоняющие",
     {{0.0f, 2.0f, -3.0f}, {10.0f, 2.0f, -3.0f},
      {3.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}}},
    {"расходящиеся",
     {{0.0f, 0.0f, 0.0f}, {10.0f, 0.0f, 0.0f},
      {-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}}},
    {"снос под порогом",
     {{0.1f, 0.3f, 0.7f}, {0.35f, -0.9f, 4.0f},
      {0.0099f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}}},
    // Квадрат этого сноса равен пороговой константе бит в бит: три слова
    // подобраны так, что 5241^2 + 130^2 + 53^2 при шаге 2^-19 даёт ровно
    // 0x38D1B717. Без такого входа «меньше» и «не больше» неразличимы, и
    // контраст, возвращающий дефект порога, проходит зелёным.
    {"снос ровно на пороге",
     {{0.1f, 0.3f, 0.7f}, {0.35f, -0.9f, 4.0f},
      {0.009996414184570312f, 0.000247955322265625f,
       0.0001010894775390625f},
      {0.0f, 0.0f, 0.0f}}},
    {"снос над порогом",
     {{0.1f, 0.3f, 0.7f}, {0.35f, -0.9f, 4.0f},
      {0.0101f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}}},
    {"сноса нет вовсе",
     {{0.1f, 0.3f, 0.7f}, {0.35f, -0.9f, 4.0f},
      {2.5f, -0.75f, 1.25f}, {2.5f, -0.75f, 1.25f}}},
    {"точки совпали",
     {{0.1f, 0.3f, 0.7f}, {0.1f, 0.3f, 0.7f},
      {0.35f, -0.9f, 4.0f}, {-1.5f, 3.7f, -0.25f}}},
    {"десятичная решётка",
     {{0.1f, 0.3f, 0.7f}, {0.35f, 0.9f, 0.75f},
      {0.1f, 0.7f, 0.3f}, {0.35f, 0.75f, 0.9f}}},
    {"почти равные произведения",
     {{16777216.0f, 1.0f, 0.0f}, {16777215.0f, 0.0f, 1.0f},
      {0.30000001f, 0.7f, 0.1f}, {0.3f, 0.70000005f, 0.1f}}},
    {"оба нуля",
     {{0.0f, kNegZero, 0.0f}, {kNegZero, 0.0f, kNegZero},
      {0.0f, 0.0f, kNegZero}, {kNegZero, kNegZero, 0.0f}}},
    {"очень мелкие",
     {{1e-30f, -1e-30f, 1e-30f}, {-1e-30f, 1e-30f, -1e-30f},
      {1e-30f, 1e-30f, -1e-30f}, {-1e-30f, -1e-30f, 1e-30f}}},
    // Разность двух близких float точна, и на такой паре сужение проверять
    // нечем по построению. Здесь порядки разнесены нарочно: 1 - 1e-9 шире
    // float, и узкий слот оригинала округляет её до единицы.
    {"разнесённые порядки в точках",
     {{1.0f, 8388608.0f, 1e10f}, {1e-9f, 0.3f, 7.0f},
      {1.25f, -0.75f, 2.5f}, {-0.5f, 3.7f, -1.5f}}},
    {"разнесённые порядки в сносе",
     {{0.1f, 0.3f, 0.7f}, {0.35f, -0.9f, 4.0f},
      {1.0f, 1.0f, 1.0f}, {1e-9f, 3e-8f, 7e-9f}}},
    {"разнесённые порядки в обоих",
     {{16777216.0f, 1e12f, 0.7f}, {0.3f, 7.0f, 1e-12f},
      {1048576.0f, 1.0f, 3.0f}, {0.1f, 1e-9f, 1e-20f}}},
    {"очень крупные",
     {{1e30f, -1e30f, 1e30f}, {-1e30f, 1e30f, -1e30f},
      {1e30f, 1e30f, -1e30f}, {-1e30f, -1e30f, 1e30f}}},
};
const unsigned kNamedCount = sizeof(kNamed) / sizeof(kNamed[0]);

// Основа для прогона по особым значениям: обычные десятичные доли, в которые
// особое значение кладётся по одной ячейке за прогон.
// Порядки здесь разнесены по той же причине, что и в наборе выше: на
// вычитании близких чисел ни одно из шести сужений не наблюдаемо.
const Pair kPlain = {{1.0f, 0.3f, 8388608.0f},
                     {1e-9f, -0.9f, 4.0f},
                     {1.0f, -0.75f, 2.5f},
                     {3e-8f, 3.7f, -1.5f}};

float* CellOf(Pair& pair, unsigned cell) {
    return &pair.here[0] + cell;
}

int RunPair(const char* what, unsigned index, const Pair& source) {
    Pair ours = source;
    Pair theirs = source;
    float ourClosing = 0.0f;
    float theirClosing = 0.0f;

    ResetCoprocessor();
    const long double ourAnswer =
        CallOurs(ours.here, ours.there, ours.hereStep, ours.thereStep,
                 &ourClosing);
    ResetCoprocessor();
    const long double theirAnswer =
        CallOriginal(theirs.here, theirs.there, theirs.hereStep,
                     theirs.thereStep, &theirClosing);

    char label[80];
    snprintf(label, sizeof label, "%s: ответ", what);
    int bad = CompareWideOne(label, index, ourAnswer, theirAnswer);
    snprintf(label, sizeof label, "%s: сближение", what);
    bad += ::nfs::diff::CompareFloats(label, &ourClosing, &theirClosing, 1);
    snprintf(label, sizeof label, "%s: входы", what);
    bad += ::nfs::diff::CompareWords(label, &ours, &theirs, sizeof ours);
    return bad;
}

int ClosestApproachCase() {
    int bad = 0;

    for (unsigned i = 0; i < kNamedCount; ++i) {
        bad += RunPair(kNamed[i].what, i, kNamed[i].p);
    }

    // Особые значения по одной ячейке за прогон: двенадцать входных слов на
    // каждое из пятнадцати значений.
    char label[80];
    for (unsigned value = 0; value < kValueCount; ++value) {
        for (unsigned cell = 0; cell < 12; ++cell) {
            Pair seeded = kPlain;
            *CellOf(seeded, cell) = kValues[value];
            snprintf(label, sizeof label, "особое в ячейке %u", cell);
            bad += RunPair(label, value, seeded);
        }
    }

    // Приёмник внутри второй точки: тело дочитывает все четыре тройки прежде,
    // чем написать в него, и обе стороны обязаны ответить одинаково.
    {
        Pair ours = kPlain;
        Pair theirs = kPlain;
        ResetCoprocessor();
        const long double ourAnswer =
            CallOurs(ours.here, ours.there, ours.hereStep, ours.thereStep,
                     &ours.there[1]);
        ResetCoprocessor();
        const long double theirAnswer =
            CallOriginal(theirs.here, theirs.there, theirs.hereStep,
                         theirs.thereStep, &theirs.there[1]);
        bad += CompareWideOne("приёмник внутри второй точки", 0, ourAnswer,
                              theirAnswer);
        bad += ::nfs::diff::CompareWords("приёмник внутри второй точки",
                                         &ours, &theirs, sizeof ours);
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0076f010, "TimeToClosestApproach", ClosestApproachCase);
