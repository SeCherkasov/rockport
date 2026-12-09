#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x0046B1F0 — доворот прицела к запрошенной позе.
//
// Наружу тело зовёт пять вещей, и все пять в образе. Три из них чистые:
// приведение к единичной длине (0x0045F490), «основа плюс шаг на множитель»
// (0x0045F640) и закрытие приёмника (0x00467BB0). Две остальные заслуживают
// слова.
//
// 0x00651790 берёт три слова со стека и передаёт их в 0x00649CB0, а тот пишет
// **в приёмник** — ecx проходит насквозь. Никакой глобали за этим нет, и
// приёмник здесь обычный блок пары.
//
// 0x00653790 читает кусочно-заданную кривую, и объект её — глобаль
// 0x009111F0: указатель на пары «где, сколько» и число пар следом. В образе
// это bss, то есть нули, и с нулями кривая уходит по ветви «пар меньше двух»
// сразу. Стенд поэтому сажает её сам — иначе весь основной путь тела
// проверялся бы на одной ветви из четырёх. Пары заданы по возрастанию, а
// запрашиваемое место берётся и до первой, и после последней, и между.
//
// Часы 0x00925AE8 тоже сажаются: разность между ними и меткой в объекте —
// **знаковое** слово, и в наборе она берётся по обе стороны от нуля и такой,
// чтобы пробег вышел и выше единицы, и ниже нуля, и между.
//
// Отдельно берётся то, чего механическая проверка не видит: оригинал сбрасывает
// пробег в четыре байта и дальше сравнивает с нулём **широкое** значение, а с
// единицей — сброшенное. Написанное одной переменной это дало бы другой ответ
// на границе, и контроль на этом стоит рядом с разбором.

namespace nfs::math {
void NFS_THISCALL BlendTowardRequest_46b1f0(void* self, const void* request,
                                            bool finish);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::MakeWritable;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(void*, const void*, bool);

const unsigned kCurveSlot = 0x009111f0u;
const unsigned kClockSlot = 0x00925ae8u;

Twin<0x100> g_self;
Twin<0x80> g_pose;
Twin<0x100> g_sink;

short g_request = 0;

// Пары кривой: «где» и «сколько», по возрастанию первого.
alignas(16) float g_curve[2 * 6];

int Run(const char* what, unsigned label, bool havePose, bool finish) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    if (havePose) {
        g_self.SeedPointer(0x80u, g_pose);
    } else {
        g_self.SeedNull(0x80u);
    }
    g_self.SeedPointer(0x90u, g_sink);

    ResetCoprocessor();
    nfs::math::BlendTowardRequest_46b1f0(g_self.Ours(), &g_request, finish);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x0046b1f0u)(g_self.Theirs(), &g_request, finish);

    int bad = g_self.Compare(name);
    bad += g_pose.Compare(name);
    bad += g_sink.Compare(name);
    return bad;
}

const float kAxes[][3] = {
    {1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f},
    {0.1f, 0.3f, 0.7f},
    {-0.35f, 0.7f, -0.1f},
    {0.0f, 0.0f, 0.0f},
    {3.0f, -4.0f, 5.0f},
};
const unsigned kAxisCount = sizeof(kAxes) / sizeof(kAxes[0]);

// Место на кривой: до первой пары, после последней и три раза между.
const float kPlaces[] = {-1.0f, 0.0f, 0.15f, 0.35f, 0.7f, 1.0f, 5.0f};
const unsigned kPlaceCount = sizeof(kPlaces) / sizeof(kPlaces[0]);

// Метка: разность с часами по обе стороны нуля и по обе стороны единицы
// пробега. Часы стоят на 0x40000000, метка отсчитывается от них.
const int kStamps[] = {0, -1, 1, 1000, 8000, 8192, -8000, 100000};
const unsigned kStampCount = sizeof(kStamps) / sizeof(kStamps[0]);

void Prepare(unsigned axis, unsigned target, float place, int stamp) {
    g_self.Fill(0x4b);
    g_pose.Fill(0x4b);
    g_sink.Fill(0x4b);

    for (unsigned i = 0; i < 3; ++i) {
        g_pose.Seed(0x00u + i * 4u, kAxes[axis][i]);
        g_pose.Seed(0x50u + i * 4u, kAxes[target][i]);
    }
    g_pose.Seed(0x10u, place);

    *reinterpret_cast<unsigned*>(kClockSlot) = 0x40000000u;
    g_self.SeedWord(0xa8u, 0x40000000u - static_cast<unsigned>(stamp));

    // Приёмник: обнулить те слова, которые обе стороны переставляют, чтобы
    // заливка не читалась как число.
    static const unsigned kSinkCells[] = {0x00u, 0x04u, 0x08u, 0x0cu, 0x2cu,
                                          0x30u, 0x34u, 0x38u, 0x58u, 0x5cu,
                                          0x60u, 0x64u};
    for (unsigned k = 0; k < sizeof(kSinkCells) / sizeof(kSinkCells[0]); ++k) {
        g_sink.Seed(kSinkCells[k], static_cast<float>(k) * 0.25f);
    }
}

int BlendRequestCase() {
    if (!MakeWritable(kCurveSlot, 8) || !MakeWritable(kClockSlot, 4)) {
        printf("    глобали не открылись на запись\n");
        return 1;
    }
    static const float kPairs[6][2] = {{0.0f, 0.0f},   {0.1f, 0.25f},
                                       {0.3f, 0.5f},   {0.35f, 0.7f},
                                       {0.7f, 0.9f},   {1.0f, 1.0f}};
    for (unsigned i = 0; i < 6; ++i) {
        g_curve[2 * i] = kPairs[i][0];
        g_curve[2 * i + 1] = kPairs[i][1];
    }
    *reinterpret_cast<float**>(kCurveSlot) = g_curve;
    *reinterpret_cast<int*>(kCurveSlot + 4) = 6;

    int bad = 0;
    unsigned label = 0;

    // Вид запроса: пять просят доворот, остальные уходят на сброс.
    static const short kKinds[] = {0, 1, 2, 3, 4, 5, 6, 7, -1, 0x100};
    for (unsigned k = 0; k < sizeof(kKinds) / sizeof(kKinds[0]); ++k) {
        for (unsigned a = 0; a < kAxisCount; ++a) {
            g_request = kKinds[k];
            Prepare(a, (a + 2) % kAxisCount, 0.35f, 1000);
            bad += Run("вид запроса", label++, true, false);
        }
    }

    // Основной путь: ось, цель, место на кривой, метка.
    g_request = 2;
    for (unsigned a = 0; a < kAxisCount; ++a) {
        for (unsigned t = 0; t < kAxisCount; ++t) {
            for (unsigned p = 0; p < kPlaceCount; ++p) {
                Prepare(a, t, kPlaces[p], 1000);
                bad += Run("доворот", label++, true, false);
            }
        }
    }

    for (unsigned a = 0; a < kAxisCount; ++a) {
        for (unsigned s = 0; s < kStampCount; ++s) {
            Prepare(a, (a + 3) % kAxisCount, 0.35f, kStamps[s]);
            bad += Run("пробег", label++, true, false);
            Prepare(a, (a + 3) % kAxisCount, 0.35f, kStamps[s]);
            bad += Run("пробег с закрытием", label++, true, true);
        }
    }

    // Позы нет: сброс обязан выйти, не тронув приёмника. Виды берутся только
    // те, что на сброс и уходят: у вида, просящего доворот, оригинал читает
    // цель по нулевому указателю и падает — это не край поведения, а вход,
    // которого у него не бывает.
    static const short kResetKinds[] = {0, 1, 7, -1, 0x100};
    for (unsigned k = 0; k < sizeof(kResetKinds) / sizeof(kResetKinds[0]);
         ++k) {
        g_request = kResetKinds[k];
        Prepare(0, 1, 0.35f, 1000);
        bad += Run("позы нет", label++, false, false);
    }

    // Запроса нет вовсе.
    Prepare(0, 1, 0.35f, 1000);
    g_self.SeedPointer(0x90u, g_sink);
    g_self.SeedPointer(0x80u, g_pose);
    ResetCoprocessor();
    nfs::math::BlendTowardRequest_46b1f0(g_self.Ours(), nullptr, false);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x0046b1f0u)(g_self.Theirs(), nullptr, false);
    bad += g_self.Compare("запроса нет");
    bad += g_pose.Compare("запроса нет");
    bad += g_sink.Compare("запроса нет");

    // Особые значения по одному на прогон: ось, цель, место на кривой и
    // накрен, который у позы делит слово с третьей составляющей цели.
    g_request = 3;
    static const unsigned kPoseCells[] = {0x00u, 0x04u, 0x08u, 0x10u,
                                          0x50u, 0x54u, 0x58u};
    for (unsigned c = 0; c < sizeof(kPoseCells) / sizeof(kPoseCells[0]); ++c) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(2, 3, 0.35f, 1000);
            g_pose.Seed(kPoseCells[c], kValues[v]);
            bad += Run("особое в позе", label++, true, false);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0046b1f0, "BlendTowardRequest", BlendRequestCase);
