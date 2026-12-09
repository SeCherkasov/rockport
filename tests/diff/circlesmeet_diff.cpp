#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x0041A2C0 — встретятся ли два круга, едущие по земле.
//
// Проверять здесь надо три разные вещи, и наборы данных у них разные.
//
// Первое — сама геометрия: ответ выбирается двумя сравнениями с не-числовым
// исходом, и оба разобраны по маске. Доля хода сторожится на 0x0041A363
// маской 0x41 с `jnp`: «меньше» и «равно» уходят к нулю, «больше» и
// «несравнимы» остаются, то есть это обычное `<=` языка. Сумма радиусов
// сторожится на 0x0041A464 маской 0x5 с `jp`: к нулю уходит одно только
// упорядоченное «меньше», и это тоже обычное `<`. Обе полярности проверяются
// подстановкой не-числа в радиусы и в точки.
//
// Второе — четыре сужения. Доля хода кладётся `fstp [esp+0x10]` на
// 0x0041A34F, три поля прямой — `fstp [esp+0x68]`, `[esp+0x6c]` и `[esp+0x70]`
// на 0x0041A3B9, 0x0041A3D6 и 0x0041A3FD, квадрат расстояния — `fstp
// [esp+0x50]` на 0x0041A43D. Промах в любом из них виден только на числах,
// у которых младший бит решает исход сравнения, поэтому в наборе есть решётка
// десятичных долей, а не одни степени двойки.
//
// Третье — шестнадцать ячеек четырёх точек, и здесь надо сразу сказать, чего
// этот разбор не докажет. Всё, что оригинал не считает, а несёт, он несёт
// через обычный регистр (`mov ecx,[eax]` на 0x0041A2CD и семь таких же), и в
// подмене это написано переносом слова. Отличить перенос от загрузки можно
// только сигнальным не-числом, а до ответа сигнальность здесь не доживает:
// наружу выходит доля хода или ноль, и всякая арифметика по пути гасит
// не-число в тихое. Замер это подтверждает — с присваиванием вместо переноса
// стенд сходится на всех 587 разборах. Ячейки со значениями kValues всё равно
// нужны: они проверяют обе полярности и то, что ячейки 1 и 3 тело не читает.
// Но перенос словом держится дизассемблером, а не этим файлом.

namespace nfs::math {
float CirclesMeetOnGround_41a2c0(const float* first_start,
                                 const float* first_end, float first_radius,
                                 const float* second_start,
                                 const float* second_end, float second_radius);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareWords;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;

using Fn = float(const float*, const float*, float, const float*, const float*,
                 float);

// Точка занимает четыре слова: тело читает нулевое и второе, четвёртое здесь
// только затем, чтобы подстановка не-числа в третье слово доказывала, что его
// никто не трогает.
struct Point {
    float v[4];
};

struct Case {
    const char* name;
    Point firstStart;
    Point firstEnd;
    float firstRadius;
    Point secondStart;
    Point secondEnd;
    float secondRadius;
};

// Адрес берётся здесь, а не приходит аргументом: при -O3 `-fipa-cp-clone`
// клонирует функцию по константному указателю в параметре, и в клоне вызов по
// такому указателю пропадает молча вместе со всем кодом за ним.
int Run(const Case& c, unsigned label) {
    Fn* const original = nfs::OriginalAt<Fn>(0x0041a2c0u);

    ResetCoprocessor();
    const float ours = nfs::math::CirclesMeetOnGround_41a2c0(
        c.firstStart.v, c.firstEnd.v, c.firstRadius, c.secondStart.v,
        c.secondEnd.v, c.secondRadius);
    ResetCoprocessor();
    const float theirs =
        original(c.firstStart.v, c.firstEnd.v, c.firstRadius, c.secondStart.v,
                 c.secondEnd.v, c.secondRadius);

    char what[64];
    snprintf(what, sizeof(what), "%s[%u]", c.name, label);
    return CompareWords(what, &ours, &theirs, sizeof(ours));
}

// Высота у всех точек намеренно не нулевая: тело обязано её выбросить, и
// подстановка не-числа именно туда это проверяет.
const Case kNamed[] = {
    // Едут навстречу и сходятся заведомо: доля хода в середине.
    {"навстречу",
     {{0.0f, 5.0f, 0.0f, 0.0f}}, {{10.0f, 5.0f, 0.0f, 0.0f}}, 1.0f,
     {{10.0f, -3.0f, 0.0f, 0.0f}}, {{0.0f, -3.0f, 0.0f, 0.0f}}, 1.0f},
    // Те же, но радиусы малы: сближение есть, касания нет.
    {"мимо",
     {{0.0f, 5.0f, 0.0f, 0.0f}}, {{10.0f, 5.0f, 0.0f, 0.0f}}, 0.01f,
     {{10.0f, -3.0f, 4.0f, 0.0f}}, {{0.0f, -3.0f, 4.0f, 0.0f}}, 0.01f},
    // Расходятся: 0x0041A230 отвечает нулём, и первый сторож уводит к нулю.
    {"врозь",
     {{0.0f, 1.0f, 0.0f, 0.0f}}, {{-10.0f, 1.0f, 0.0f, 0.0f}}, 1.0f,
     {{4.0f, 2.0f, 0.0f, 0.0f}}, {{14.0f, 2.0f, 0.0f, 0.0f}}, 1.0f},
    // Стоят на месте оба: шага нет вовсе.
    {"стоят",
     {{1.0f, 3.0f, 2.0f, 0.0f}}, {{1.0f, 3.0f, 2.0f, 0.0f}}, 1.0f,
     {{3.0f, 4.0f, 2.0f, 0.0f}}, {{3.0f, 4.0f, 2.0f, 0.0f}}, 1.0f},
    // Ровно касаются: сумма радиусов равна зазору, и маска 0x5 обязана
    // оставить этот исход на стороне доли хода, а не нуля.
    {"касание",
     {{0.0f, 0.0f, 0.0f, 0.0f}}, {{0.0f, 0.0f, 0.0f, 0.0f}}, 1.5f,
     {{3.0f, 0.0f, 0.0f, 0.0f}}, {{0.0f, 0.0f, 0.0f, 0.0f}}, 1.5f},
    // Ход по обеим осям сразу, с ненулевой высотой у всех четырёх точек.
    {"по диагонали",
     {{-4.0f, 7.0f, -4.0f, 0.0f}}, {{4.0f, -2.0f, 4.0f, 0.0f}}, 0.7f,
     {{4.0f, 9.0f, -4.0f, 0.0f}}, {{-4.0f, 3.0f, 4.0f, 0.0f}}, 0.7f},
    // Радиусы нулевые: сумма ноль, и к нулю уходит всякий ненулевой зазор.
    {"радиусы ноль",
     {{0.0f, 0.0f, 0.0f, 0.0f}}, {{6.0f, 0.0f, 0.0f, 0.0f}}, 0.0f,
     {{6.0f, 0.0f, 0.1f, 0.0f}}, {{0.0f, 0.0f, 0.1f, 0.0f}}, 0.0f},
    // Радиусы отрицательные: сумма меньше нуля, а зазор не бывает меньше.
    {"радиусы ниже нуля",
     {{0.0f, 0.0f, 0.0f, 0.0f}}, {{6.0f, 0.0f, 0.0f, 0.0f}}, -1.0f,
     {{6.0f, 0.0f, 0.0f, 0.0f}}, {{0.0f, 0.0f, 0.0f, 0.0f}}, -1.0f},
    // Десятичные доли: младший бит каждого из четырёх сужений в деле.
    {"доли",
     {{0.1f, 0.35f, 0.7f, 0.0f}}, {{1.3f, 0.9f, -0.7f, 0.0f}}, 0.35f,
     {{0.9f, 0.25f, -0.3f, 0.0f}}, {{-0.3f, 0.7f, 0.55f, 0.0f}}, 0.35f},
    {"доли, длинный ход",
     {{-12.3f, 0.7f, 5.9f, 0.0f}}, {{7.7f, 0.7f, -14.1f, 0.0f}}, 3.3f,
     {{9.1f, 0.35f, 6.3f, 0.0f}}, {{-10.9f, 0.35f, -13.7f, 0.0f}}, 3.3f},
    // Крайние порядки: квадрат расстояния переполняет float, корень — нет.
    {"крайние порядки",
     {{0.0f, 0.0f, 0.0f, 0.0f}}, {{1e30f, 0.0f, 0.0f, 0.0f}}, 1e15f,
     {{1e30f, 0.0f, 1e30f, 0.0f}}, {{0.0f, 0.0f, 1e30f, 0.0f}}, 1e15f},
    // Доля хода много меньше единицы: узкая доля решает три поля прямой.
    {"короткое сближение",
     {{0.0f, 0.0f, 0.0f, 0.0f}}, {{1e-6f, 0.0f, 0.0f, 0.0f}}, 1.0f,
     {{1e-6f, 0.0f, 0.0f, 0.0f}}, {{0.0f, 0.0f, 0.0f, 0.0f}}, 1.0f},
};
const unsigned kNamedCount = sizeof(kNamed) / sizeof(kNamed[0]);

int CirclesMeetCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned i = 0; i < kNamedCount; ++i) {
        bad += Run(kNamed[i], label++);
    }

    // Решётка: обе точки первого круга ходят по десятичным долям, второй круг
    // идёт навстречу. Проверяются сами сужения, а не ветвление.
    static const float kPlain[] = {-2.3f, -0.7f, -0.35f, 0.0f,  0.1f,
                                   0.35f, 0.7f,  1.3f,   2.9f,  7.1f};
    const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);
    for (unsigned a = 0; a < kPlainCount; ++a) {
        for (unsigned b = 0; b < kPlainCount; ++b) {
            for (unsigned r = 0; r < kPlainCount; ++r) {
                Case c = kNamed[8];
                c.name = "решётка";
                c.firstEnd.v[0] = kPlain[a];
                c.firstEnd.v[2] = kPlain[b];
                c.secondStart.v[0] = kPlain[b];
                c.secondEnd.v[2] = kPlain[a];
                c.firstRadius = kPlain[r];
                c.secondRadius = kPlain[kPlainCount - 1 - r];
                bad += Run(c, label++);
            }
        }
    }

    // Особые значения в каждой из шестнадцати ячеек четырёх точек. Ячейки 1 и
    // 3 тело не читает вовсе, и разбор обязан это подтвердить: подстановка
    // сигнального не-числа туда не должна менять ответ ни на одной стороне.
    Point Case::*const kPoints[] = {&Case::firstStart, &Case::firstEnd,
                                    &Case::secondStart, &Case::secondEnd};
    for (unsigned base = 0; base < 2; ++base) {
        for (unsigned p = 0; p < 4; ++p) {
            for (unsigned cell = 0; cell < 4; ++cell) {
                for (unsigned v = 0; v < kValueCount; ++v) {
                    Case c = kNamed[base == 0 ? 0 : 8];
                    c.name = "особое в точке";
                    (c.*kPoints[p]).v[cell] = kValues[v];
                    bad += Run(c, label++);
                }
            }
        }
    }

    // Особые значения в обоих радиусах: это второй сторож, маска 0x5 с `jp`.
    for (unsigned base = 0; base < 2; ++base) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Case c = kNamed[base == 0 ? 0 : 1];
            c.name = "особое в первом радиусе";
            c.firstRadius = kValues[v];
            bad += Run(c, label++);

            Case d = kNamed[base == 0 ? 0 : 1];
            d.name = "особое во втором радиусе";
            d.secondRadius = kValues[v];
            bad += Run(d, label++);
        }
    }

    // Один и тот же буфер сразу под несколько аргументов: тело вычитывает все
    // четыре точки до первого вызова, так что это законно.
    {
        Case c = kNamed[0];
        c.name = "начало и конец совпадают";
        c.firstEnd = c.firstStart;
        c.secondEnd = c.secondStart;
        bad += Run(c, label++);
    }
    {
        Case c = kNamed[0];
        c.name = "все четыре точки одна";
        c.firstEnd = c.firstStart;
        c.secondStart = c.firstStart;
        c.secondEnd = c.firstStart;
        bad += Run(c, label++);
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0041a2c0, "CirclesMeetOnGround", CirclesMeetCase);
