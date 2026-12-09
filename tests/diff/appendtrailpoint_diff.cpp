#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x0072B780 — приём точки в след.
//
// Наружу тело зовёт пять вещей, и все пять в образе и самодостаточны:
// приведение к единичной длине (0x0045F490), заливка отрезка (0x00721FC0),
// рост коробки по шару (0x0045FC60), слияние двух коробок (0x0045FD30) и
// усечение через `_ftol` (0x007C4B80). Ни одна из них не читает глобали,
// которых в стенде нет: всё, что они берут по абсолютному адресу, —
// константы `.rdata`.
//
// Разбирается здесь не арифметика, а решение. Тело выбирает между тремя
// исходами — сбросить след, влить точку в последний отрезок, добавить новый, —
// и выбор идёт по двум величинам:
//
//     turn    = 1 − скалярное произведение нового направления с прежним
//     carried = длина шага + то, что последний отрезок уже нёс
//
// Пороги у них 0.2, 0.002, 0.25 и 3.0, и набор входов подобран так, чтобы
// каждый из четырёх был перейдён по обе стороны и задет вплотную. Направления
// задаются парой «косинус, синус» в плоскости XZ при прежнем направлении
// (1, 0, 0): тогда `turn` и есть `1 − cos`, и косинусы взяты у самих порогов и
// в 1e-4 и 1e-7 от них.
//
// Отдельно берётся то, чего механическая проверка не видит: длина шага и
// сумма приходят к сравнениям **округлёнными до четырёх байт** (`fstp
// [esp+0x1c]` на 0x0072B7EF и 0x0072B832), а поворот сравнивается **широким** —
// `fcom` на 0x0072B83A не снимает его со стека, и 0x0072B87E спрашивает о
// втором пороге те же восемьдесят бит.

namespace nfs::math {
int NFS_THISCALL SkidSet_AddSegment(void* self, const float* point,
                                         const float* colour, int, float level);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareInt;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = int NFS_THISCALL(void*, const float*, const float*, int, float);

// Объект: восемь отрезков по шестнадцать байт с 0x70, счётчик на 0xF0,
// середина коробки на 0x100..0x108.
Twin<0x110> g_self;
// Владелец: его коробка живёт по +0x30 и +0x40.
Twin<0x60> g_owner;
// То, через что сброс зануляет и что потом забывает.
Twin<0x10> g_sink;

float g_point[3];
float g_colour[3];

// Прежняя точка следа, от которой считается шаг.
const float kPrevious[3] = {1.0f, 2.0f, 3.0f};

// «Косинус, синус» в плоскости XZ. Прежнее направление всегда (1, 0, 0),
// поэтому поворот равен единице без косинуса, и пороги 0.2 и 0.002 стоя́т
// на 0.8 и 0.998.
const float kTurns[][2] = {
    {1.0f, 0.0f},
    {0.999998987f, 0.00142357188f},
    {0.998000026f, 0.063213516f},
    {0.998099983f, 0.0616151317f},
    {0.997900009f, 0.0647732331f},
    {0.998000085f, 0.063212575f},
    {0.997999907f, 0.063215398f},
    {0.800000012f, 0.599999984f},
    {0.800100029f, 0.599866605f},
    {0.799899995f, 0.600133316f},
    {0.800000072f, 0.599999905f},
    {0.799999893f, 0.600000143f},
    {0.5f, 0.866025404f},
    {0.0f, 1.0f},
    {-0.300000012f, 0.953939198f},
    {-1.0f, 0.0f},
};
const unsigned kTurnCount = sizeof(kTurns) / sizeof(kTurns[0]);

// Длина шага и то, что отрезок уже нёс: сумма обязана лечь по обе стороны от
// 0.25 и от 3.0 и попасть на них ровно.
const float kSteps[] = {0.0f, 0.01f, 0.1f, 0.15f, 0.25f, 1.0f, 3.0f, 7.5f};
const unsigned kStepCount = sizeof(kSteps) / sizeof(kSteps[0]);

const float kCarried[] = {0.0f, 0.1f, 0.24f, 0.25f, 2.9f, 3.0f, 3.1f};
const unsigned kCarriedCount = sizeof(kCarried) / sizeof(kCarried[0]);

void Prepare(int count, unsigned turn, float step, float carried);

void Prepare(int count, unsigned turn, float step, float carried) {
    g_self.Fill(0x4b);
    g_owner.Fill(0x4b);
    g_sink.Fill(0x4b);

    // Прежнее направление — ось X.
    g_self.Seed(0x10u, 1.0f);
    g_self.Seed(0x14u, 0.0f);
    g_self.Seed(0x18u, 0.0f);
    g_self.Seed(0x20u, carried);

    g_self.SeedWord(0xf0u, static_cast<unsigned>(count));

    // Отрезки: у каждого своя точка, чтобы шаг от последнего был виден.
    for (int i = 0; i < 8; ++i) {
        const unsigned base = 0x70u + 16u * static_cast<unsigned>(i);
        g_self.Seed(base + 0x0u, kPrevious[0] + static_cast<float>(i) * 0.5f);
        g_self.Seed(base + 0x4u, kPrevious[1]);
        g_self.Seed(base + 0x8u, kPrevious[2]);
        g_self.SeedWord(base + 0xcu, 0u);
    }

    // Коробка следа и коробка владельца.
    for (unsigned i = 0; i < 3; ++i) {
        g_self.Seed(0x50u + i * 4u, 10.0f + static_cast<float>(i));
        g_self.Seed(0x60u + i * 4u, -10.0f - static_cast<float>(i));
        g_owner.Seed(0x30u + i * 4u, 20.0f + static_cast<float>(i));
        g_owner.Seed(0x40u + i * 4u, -20.0f - static_cast<float>(i));
    }
    for (unsigned i = 0; i < 3; ++i) {
        g_self.Seed(0x100u + i * 4u, 0.0f);
    }

    // Новая точка: шаг заданной длины в заданную сторону от точки последнего
    // отрезка. При счётчике меньше единицы шаг не считается вовсе, но точка
    // всё равно уходит в заливку отрезка.
    const int last = count >= 1 ? count - 1 : 0;
    const float fromX = kPrevious[0] + static_cast<float>(last) * 0.5f;
    g_point[0] = fromX + kTurns[turn][0] * step;
    g_point[1] = kPrevious[1];
    g_point[2] = kPrevious[2] + kTurns[turn][1] * step;

    g_colour[0] = 0.25f;
    g_colour[1] = 0.7f;
    g_colour[2] = 1.0f;
}

// Пары «накопленное, шаг», у которых точная сумма и её округление до четырёх
// байт лежат по разные стороны порога. Оригинал сравнивает округлённое
// (`fstp [esp+0x1c]` на 0x0072B832, и обе проверки читают записанное), поэтому
// без этих пар разбор про округление суммы не спрашивает вовсе: на обычных
// числах широкая и узкая отвечают одинаково.
//
// Шаг задаётся смещением новой точки от точки последнего отрезка, а та
// сажается в ноль: от единицы шаг в 2^-27 не представим и до сложения не
// доживает.
const float kEdges[][2] = {
    {0.24999998509883881f, 7.4505805969238281e-09f},
    {0.25f, 7.4505805969238281e-09f},
    {0.25f, 1.4901161193847656e-08f},
    {0.24999997019767761f, 2.2351741790771484e-08f},
    {0.24999998509883881f, 3.7252902984619141e-09f},
    {2.9999997615814209f, 1.1920928955078125e-07f},
    {3.0f, 5.9604644775390625e-08f},
    {3.0f, 1.1920928955078125e-07f},
    {2.9999995231628418f, 3.5762786865234375e-07f},
    {2.9999997615814209f, 5.9604644775390625e-08f},
};
const unsigned kEdgeCount = sizeof(kEdges) / sizeof(kEdges[0]);

// Тот же объект, но точка последнего отрезка в нуле, а прежнее направление
// вдоль X заданной длины: тогда скалярное произведение равно этой длине точно,
// и поворот выбирается числом. 1.0 уводит его под второй порог (влить решает
// только сумма против 3.0), 0.9 ставит между порогами (влить решает только
// сумма против 0.25).
void PrepareEdge(float carried, float step, float along) {
    Prepare(3, 0, 0.0f, carried);

    g_self.Seed(0x10u, along);
    g_self.Seed(0x14u, 0.0f);
    g_self.Seed(0x18u, 0.0f);

    for (unsigned i = 0; i < 3; ++i) {
        g_self.Seed(0x90u + i * 4u, 0.0f);
    }

    g_point[0] = step;
    g_point[1] = 0.0f;
    g_point[2] = 0.0f;
}

int Run(const char* what, unsigned label, bool haveSink, float level) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    g_self.SeedPointer(0x24u, g_owner);
    if (haveSink) {
        g_self.SeedPointer(0x2cu, g_sink);
    } else {
        g_self.SeedNull(0x2cu);
    }

    ResetCoprocessor();
    const int ours = nfs::math::SkidSet_AddSegment(g_self.Ours(), g_point,
                                                        g_colour, 0, level);
    ResetCoprocessor();
    const int theirs = nfs::OriginalAt<Fn>(0x0072b780u)(g_self.Theirs(), g_point,
                                                        g_colour, 0, level);

    int bad = CompareInt(name, label, ours, theirs);
    bad += g_self.Compare(name);
    bad += g_owner.Compare(name);
    bad += g_sink.Compare(name);
    return bad;
}

int AppendTrailPointCase() {
    int bad = 0;
    unsigned label = 0;

    // Поворот: все шестнадцать направлений при пробеге, который сам по себе ни
    // одного порога не переходит.
    for (unsigned t = 0; t < kTurnCount; ++t) {
        Prepare(3, t, 0.05f, 0.1f);
        bad += Run("поворот", label++, true, 0.5f);
    }

    // Пробег: шаг и накопленное, при повороте настолько малом, что вливание
    // решается только суммой.
    for (unsigned s = 0; s < kStepCount; ++s) {
        for (unsigned c = 0; c < kCarriedCount; ++c) {
            Prepare(3, 0, kSteps[s], kCarried[c]);
            bad += Run("пробег", label++, true, 0.5f);
        }
    }

    // То же при повороте выше второго порога, но ниже первого: там сумма
    // решает одна.
    for (unsigned s = 0; s < kStepCount; ++s) {
        for (unsigned c = 0; c < kCarriedCount; ++c) {
            Prepare(3, 2, kSteps[s], kCarried[c]);
            bad += Run("пробег при повороте", label++, true, 0.5f);
        }
    }

    // Число отрезков: ноль и один шага не дают вовсе, восемь отказывает
    // добавлять и отвечает единицей, а влить — вливает.
    for (int count = 0; count <= 8; ++count) {
        Prepare(count, 0, 0.05f, 0.1f);
        bad += Run("отрезков, вливание", label++, true, 0.5f);
        // Поворот ровно на первом пороге его не переходит, а сумма выше
        // 0.25 закрывает вливание: только так путь и доходит до отказа по
        // восьми. Резким поворотом сюда не попасть — он уводит на сброс.
        Prepare(count, 7, 1.0f, 2.9f);
        bad += Run("отрезков, добавление", label++, true, 0.5f);
        Prepare(count, 7, 0.05f, 0.1f);
        bad += Run("отрезков, у порога", label++, true, 0.5f);
    }

    // Девять отрезков. Отказ у оригинала написан равенством — `cmp ecx,0x8;
    // jne` на 0x0072B8A5, — а не «не меньше»: на девяти он добавляет, и без
    // этого входа два написания неразличимы. Объекта с девятью отрезками в
    // игре не бывает, но ответ на него у обеих сторон определён, и стенд
    // спрашивает именно про написание.
    //
    // Точка «последнего отрезка» читается при этом по +0xF0, то есть по
    // самому счётчику: её x — это девятка, прочитанная как вещественное
    // (почти ноль), а y и z лежат в заливке. Обе сажаются в ноль — иначе шаг
    // выходит длиной в миллионы, поворот уходит за первый порог и путь
    // сворачивает на сброс, до отказа не доходя.
    Prepare(8, 7, 1.0f, 2.9f);
    g_self.SeedWord(0xf0u, 9u);
    g_self.Seed(0xf4u, 0.0f);
    g_self.Seed(0xf8u, 0.0f);
    g_point[0] = 0.8f;
    g_point[1] = 0.0f;
    g_point[2] = 0.6f;
    bad += Run("отрезков девять", label++, true, 0.5f);

    // Сброс: поворот резче первого порога, с приёмником и без него.
    for (unsigned t = 12; t < kTurnCount; ++t) {
        Prepare(3, t, 0.05f, 0.1f);
        bad += Run("сброс", label++, true, 0.5f);
        Prepare(3, t, 0.05f, 0.1f);
        bad += Run("сброс без приёмника", label++, false, 0.5f);
    }

    // У самого порога: сумма, у которой округление до четырёх байт переводит
    // её через 0.25 или через 3.0.
    for (unsigned e = 0; e < kEdgeCount; ++e) {
        PrepareEdge(kEdges[e][0], kEdges[e][1], 0.9f);
        bad += Run("у порога вливания", label++, true, 0.5f);
        PrepareEdge(kEdges[e][0], kEdges[e][1], 1.0f);
        bad += Run("у порога пробега", label++, true, 0.5f);
    }

    // Уровень: он умножается на 255 широким и усекается через `_ftol`, у
    // которого на выходе за диапазон свой ответ.
    //
    // Последние четыре стоя́т у целой границы: точное произведение чуть ниже
    // целого, а округлённое до четырёх байт равно ему, и усечение отвечает
    // разными числами. Ниже единицы такой пары нет вовсе — произведение там
    // короче мантиссы, — поэтому уровень взят выше её.
    static const float kLevels[] = {0.0f,
                                    0.5f,
                                    1.0f,
                                    -0.5f,
                                    0.999f,
                                    0.00195f,
                                    100.0f,
                                    1e30f,
                                    1.0078431367874146f,
                                    1.0156862735748291f,
                                    1.0235294103622437f,
                                    1.0313725471496582f};
    for (unsigned l = 0; l < sizeof(kLevels) / sizeof(kLevels[0]); ++l) {
        Prepare(3, 0, 0.05f, 0.1f);
        bad += Run("уровень", label++, true, kLevels[l]);
    }

    // Особые значения по одному на прогон: новая точка, точка последнего
    // отрезка, прежнее направление, накопленное и коробка.
    static const unsigned kCells[] = {0x10u, 0x14u, 0x18u, 0x20u,
                                      0x50u, 0x60u, 0xa0u, 0xa8u};
    for (unsigned c = 0; c < sizeof(kCells) / sizeof(kCells[0]); ++c) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(3, 2, 0.05f, 0.1f);
            g_self.Seed(kCells[c], kValues[v]);
            bad += Run("особое в объекте", label++, true, 0.5f);
        }
    }

    // То же ещё дважды, и оба раза ради не-числа в сумме: у неё две проверки,
    // и у каждой свой исход для «несравнимо». Поворот в ноль делает нижний
    // порог заведомо пройденным, и тогда вливание решает одна проверка на 3.0
    // (`test ah,0x41` на 0x0072B89C: не-число на её ветку не уходит). Поворот
    // ровно на первом пороге оставляет решать нижнюю проверку на 0.25
    // (`test ah,0x5` на 0x0072B874, и туда не-число не уходит тоже). Без
    // второго поворота ни та, ни другая не спрашивается вовсе: сокращённое
    // «и» не доходит до 3.0, когда нижняя уже ответила «нет».
    for (unsigned turn = 0; turn <= 7; turn += 7) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(3, turn, 0.05f, 0.1f);
            g_self.Seed(0x20u, kValues[v]);
            bad += Run("особое в накопленном", label++, true, 0.5f);
            Prepare(3, turn, 0.05f, 0.1f);
            g_point[0] = kValues[v];
            bad += Run("особое в шаге", label++, true, 0.5f);
        }
    }
    for (unsigned axis = 0; axis < 3; ++axis) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(3, 2, 0.05f, 0.1f);
            g_point[axis] = kValues[v];
            bad += Run("особое в точке", label++, true, 0.5f);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0072b780, "AppendTrailPoint", AppendTrailPointCase);
