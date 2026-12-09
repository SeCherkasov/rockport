#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x006C88D0 — точка пересечения трёх плоскостей.
//
// Аргументы приходят четырьмя регистрами (eax, edx, ecx, edi), и такой
// подписи в C++ нет, поэтому обе стороны зовутся через одинаковые голые
// переходники: они раскладывают четыре обычных аргумента по регистрам и
// уходят в вызов. Переходник кладёт edi и esi, потому что оригинал esi
// сохраняет сам, а edi не пишет вовсе.
//
// Проверять надо три разные вещи, и наборы данных у них разные.
//
// Первое — отбор по определителю. Оригинал берёт не значение, а **поле
// порядка** округлённого определителя (`and esi,0x7F800000` на 0x006C89F6):
// пустое поле — ноль или денормаль, полное — бесконечность или не-число, и
// оба отвечают нулём. Написанное сравнением с нулём, это пропустило бы
// денормаль и разделило бы на неё. Проверяется тремя наборами плоскостей:
// параллельными (определитель ноль), почти параллельными (определитель
// денормальный — три нормали, разведённые на 1e-20) и с не-числом в нормали.
//
// Второе — девять сужений произведений и одно сужение определителя. Промах в
// любом виден только на числах, у которых младший бит решает исход, поэтому в
// наборе есть решётка десятичных долей, а не одни степени двойки.
//
// Третье — и это то, ради чего разбор писался, — три суммы устроены
// по-разному. x складывается широко и округляется один раз (`fstp
// DWORD PTR [esp+0x14]` на 0x006C8AEF); y складывается широко, меняет знак
// широко и округляется только после этого (0x006C8B0D) — на битах это то же
// самое, что и у x; z округляется на половине (`fstp DWORD PTR [esp+0x34]`
// на 0x006C8AE5), третье слагаемое добавляется к округлённому, и дальше знак
// и умножение идут во всю ширину. Написать все три одинаково — значит
// разойтись в младшем разряде ровно одной из трёх ячеек, и никакая
// механическая проверка этого не скажет.

namespace nfs::math {
int IntersectThreePlanes_6c88d0(const float* third, const float* first,
                                const float* second, float* out);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareWords;
using nfs::diff::kNaN;
using nfs::diff::kInf;
using nfs::diff::kNegInf;
using nfs::diff::kNegZero;
using nfs::diff::kSignallingNaN;
using nfs::diff::ResetCoprocessor;

struct Plane {
    float v[4];
};

// Обе стороны зовутся одинаково: аргументы ложатся в eax, edx, ecx и edi.
// esi кладётся на стек потому, что он нужен под адрес цели, а не потому, что
// оригинал его портит — оригинал как раз сохраняет его сам.
__attribute__((naked)) int CallOriginal([[maybe_unused]] const float* third,
                                        [[maybe_unused]] const float* first,
                                        [[maybe_unused]] const float* second,
                                        [[maybe_unused]] float* out) {
    // Операндов у этого asm нет, поэтому знак процента одинарный.
    __asm__ volatile("push %edi\n\t"
                     "push %esi\n\t"
                     "mov 0xc(%esp), %eax\n\t"
                     "mov 0x10(%esp), %edx\n\t"
                     "mov 0x14(%esp), %ecx\n\t"
                     "mov 0x18(%esp), %edi\n\t"
                     "mov $0x6c88d0, %esi\n\t"
                     "call *%esi\n\t"
                     "pop %esi\n\t"
                     "pop %edi\n\t"
                     "ret");
    __builtin_unreachable();
}

__attribute__((naked)) int CallOurs([[maybe_unused]] const float* third,
                                    [[maybe_unused]] const float* first,
                                    [[maybe_unused]] const float* second,
                                    [[maybe_unused]] float* out) {
    __asm__ volatile("push %%edi\n\t"
                     "push %%esi\n\t"
                     "mov 0xc(%%esp), %%eax\n\t"
                     "mov 0x10(%%esp), %%edx\n\t"
                     "mov 0x14(%%esp), %%ecx\n\t"
                     "mov 0x18(%%esp), %%edi\n\t"
                     "mov %0, %%esi\n\t"
                     "call *%%esi\n\t"
                     "pop %%esi\n\t"
                     "pop %%edi\n\t"
                     "ret" ::"i"(&nfs::math::IntersectThreePlanes_6c88d0));
    __builtin_unreachable();
}

struct Case {
    const char* name;
    Plane first;
    Plane second;
    Plane third;
};

int Run(const Case& c, unsigned label) {
    // Заливка не нулевая: ноль — законный ответ, и запись нуля туда, куда
    // писать не следовало, на нулевом фоне невидима. Ответ занимает три
    // слова, четвёртое здесь затем, чтобы лишняя запись разошлась.
    unsigned ours[4] = {0xcdcdcdcdu, 0xcdcdcdcdu, 0xcdcdcdcdu, 0xcdcdcdcdu};
    unsigned theirs[4] = {0xcdcdcdcdu, 0xcdcdcdcdu, 0xcdcdcdcdu, 0xcdcdcdcdu};

    ResetCoprocessor();
    const int ourAnswer =
        CallOurs(c.third.v, c.first.v, c.second.v,
                 reinterpret_cast<float*>(ours));
    ResetCoprocessor();
    const int theirAnswer =
        CallOriginal(c.third.v, c.first.v, c.second.v,
                     reinterpret_cast<float*>(theirs));

    char what[80];
    snprintf(what, sizeof(what), "%s[%u] точка", c.name, label);
    int bad = CompareWords(what, ours, theirs, sizeof(ours));

    if (ourAnswer != theirAnswer) {
        printf("    %s[%u] ответ: оригинал %d   наша %d\n", c.name, label,
               theirAnswer, ourAnswer);
        ++bad;
    }
    return bad;
}

const Case kNamed[] = {
    // Три оси координат, смещённые: ответ ровно (1, 2, 3) и определитель 1.
    {"оси",
     {{1.0f, 0.0f, 0.0f, -1.0f}},
     {{0.0f, 1.0f, 0.0f, -2.0f}},
     {{0.0f, 0.0f, 1.0f, -3.0f}}},
    // Косые нормали с десятичными долями: тут и слышно округление.
    {"косые",
     {{0.3f, 0.7f, 0.1f, -1.7f}},
     {{0.35f, -0.1f, 0.9f, 0.3f}},
     {{-0.7f, 0.35f, 0.3f, 2.1f}}},
    // Нормали, у которых два произведения почти равны: разность выносит
    // младший бит наверх.
    {"почти равные произведения",
     {{1.0000001f, 1.0f, 0.0f, 0.1f}},
     {{1.0f, 1.0000002f, 0.0f, -0.3f}},
     {{0.0f, 0.0f, 1.0000003f, 0.7f}}},
    // Единичный масштаб, но с крупными свободными членами: суммы длинные.
    {"дальние плоскости",
     {{0.6f, 0.8f, 0.0f, -1e6f}},
     {{0.0f, 0.6f, 0.8f, 3.5e5f}},
     {{0.8f, 0.0f, 0.6f, -7.25e5f}}},
    // Две плоскости параллельны: определитель ноль, ответ ноль и ни одного
    // слова наружу.
    {"параллельные",
     {{1.0f, 0.0f, 0.0f, -1.0f}},
     {{1.0f, 0.0f, 0.0f, -2.0f}},
     {{0.0f, 0.0f, 1.0f, -3.0f}}},
    // Все три совпадают.
    {"одна и та же трижды",
     {{0.5f, 0.5f, 0.7f, -1.0f}},
     {{0.5f, 0.5f, 0.7f, -1.0f}},
     {{0.5f, 0.5f, 0.7f, -1.0f}}},
    // Определитель денормальный: поле порядка пустое, и оригинал уходит в
    // ноль, не разделив. Написанная сравнением с нулём, проверка пустила бы
    // сюда деление на 1e-40 и ответила бы бесконечностями.
    {"денормальный определитель",
     {{1.0f, 0.0f, 0.0f, -1.0f}},
     {{0.0f, 1.0f, 0.0f, -2.0f}},
     {{0.0f, 0.0f, 1e-30f, -3.0f}}},
    // Определитель мал, но нормален: делить надо.
    {"малый, но нормальный определитель",
     {{1.0f, 0.0f, 0.0f, -1.0f}},
     {{0.0f, 1.0f, 0.0f, -2.0f}},
     {{0.0f, 0.0f, 1e-20f, -3.0f}}},
    // Определитель переполняет float в бесконечность: поле порядка полное.
    {"бесконечный определитель",
     {{1e30f, 0.0f, 0.0f, -1.0f}},
     {{0.0f, 1e30f, 0.0f, -2.0f}},
     {{0.0f, 0.0f, 1e30f, -3.0f}}},
    // Нормали с нулевой длиной: определитель ноль.
    {"нулевые нормали",
     {{0.0f, 0.0f, 0.0f, -1.0f}},
     {{0.0f, 0.0f, 0.0f, -2.0f}},
     {{0.0f, 0.0f, 0.0f, -3.0f}}},
};
const unsigned kNamedCount = sizeof(kNamed) / sizeof(kNamed[0]);

// Особые значения проверяют ветвление, решётка десятичных долей —
// округление; нужны оба набора, и второго в twin.h нет.
const float kOdd[] = {
    0.0f,  kNegZero, kInf,  kNegInf, kNaN,  kSignallingNaN,
    0.1f,  0.3f,     0.7f,  0.35f,   -0.1f, -0.35f,
    1e-30f, 1e30f,   3.0f,  0.125f,
};
const unsigned kOddCount = sizeof(kOdd) / sizeof(kOdd[0]);

int IntersectPlanesCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned index = 0; index < kNamedCount; ++index) {
        bad += Run(kNamed[index], label++);
    }

    // Одно особое значение за раз в каждую из двенадцати ячеек трёх
    // плоскостей, поверх двух разных оснований: у первого определитель
    // единичный, у второго косой.
    for (unsigned base = 0; base < 2; ++base) {
        Plane Case::*const planes[3] = {&Case::first, &Case::second,
                                        &Case::third};
        for (unsigned plane = 0; plane < 3; ++plane) {
            for (unsigned cell = 0; cell < 4; ++cell) {
                for (unsigned v = 0; v < kOddCount; ++v) {
                    Case c = kNamed[base];
                    c.name = "особое в ячейке";
                    (c.*planes[plane]).v[cell] = kOdd[v];
                    bad += Run(c, label++);
                }
            }
        }
    }

    // Приёмник поверх источника: оригинал вычитывает все двенадцать полей
    // прежде первой записи (последнее чтение — `fld [eax+0xc]` на
    // 0x006C8A92, первая запись — `mov [edi],edx` на 0x006C8B3B), так что
    // такое наложение законно, и оно же ловит преждевременную запись у нас.
    {
        Plane box = kNamed[1].first;
        Case c = kNamed[1];
        int localBad = 0;
        unsigned theirs[4] = {0xcdcdcdcdu, 0xcdcdcdcdu, 0xcdcdcdcdu,
                              0xcdcdcdcdu};
        unsigned ours[4] = {0xcdcdcdcdu, 0xcdcdcdcdu, 0xcdcdcdcdu,
                            0xcdcdcdcdu};

        Plane theirFirst = box;
        ResetCoprocessor();
        const int theirAnswer = CallOriginal(c.third.v, theirFirst.v,
                                             c.second.v, theirFirst.v);
        __builtin_memcpy(theirs, theirFirst.v, sizeof(theirFirst.v));

        Plane ourFirst = box;
        ResetCoprocessor();
        const int ourAnswer =
            CallOurs(c.third.v, ourFirst.v, c.second.v, ourFirst.v);
        __builtin_memcpy(ours, ourFirst.v, sizeof(ourFirst.v));

        localBad += CompareWords("приёмник поверх первой плоскости", ours,
                                 theirs, sizeof(ours));
        if (ourAnswer != theirAnswer) {
            printf("    приёмник поверх первой: оригинал %d   наша %d\n",
                   theirAnswer, ourAnswer);
            ++localBad;
        }
        bad += localBad;
    }

    // Приёмник со сдвигом внутрь источника — на слово дальше его начала.
    // Полное совпадение адресов такое не ловит.
    {
        Case c = kNamed[1];
        float theirBox[8];
        float ourBox[8];
        for (unsigned i = 0; i < 8; ++i) {
            theirBox[i] = 0.0f;
            ourBox[i] = 0.0f;
        }
        __builtin_memcpy(theirBox, c.second.v, sizeof(c.second.v));
        __builtin_memcpy(ourBox, c.second.v, sizeof(c.second.v));

        ResetCoprocessor();
        const int theirAnswer =
            CallOriginal(c.third.v, c.first.v, theirBox, theirBox + 1);
        ResetCoprocessor();
        const int ourAnswer =
            CallOurs(c.third.v, c.first.v, ourBox, ourBox + 1);

        bad += CompareWords("приёмник на слово внутрь второй плоскости",
                            ourBox, theirBox, sizeof(ourBox));
        if (ourAnswer != theirAnswer) {
            printf("    приёмник со сдвигом: оригинал %d   наша %d\n",
                   theirAnswer, ourAnswer);
            ++bad;
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006c88d0, "IntersectThreePlanes", IntersectPlanesCase);
