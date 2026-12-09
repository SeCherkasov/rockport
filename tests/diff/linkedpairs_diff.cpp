#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x0076F140 — три пары точек, растянутых вдоль одного направления.
//
// Наружу тело зовёт четыре вещи, и все четыре в образе: два помощника, каждый
// из которых собирает направление из упакованных байт записи (0x00404390 и
// 0x007647E0), расстояние между двумя тройками (0x004100A0) и корень
// (0x005C5E80). Ни одна не трогает состояния игры.
//
// Кроме двух объектов у тела есть третий вход, и он глобальный: указатель по
// 0x009B38BC на таблицу записей по 0x20 байт, куда словами в начале записи
// заданы два номера. Стенд наводит его на свой буфер и сажает в него числа
// сам — иначе оба номера читались бы из образа и попадали в одно и то же
// место.
//
// Набор обязан развести пять вещей.
//
// Затвор: младший бит байта +0x0B записи. Снят — тело выходит, не тронув
// ничего, и это проверяется наравне с работой.
//
// Выбор помощника: он идёт по `флаг ^ сторона`, и байт стороны не маскируется
// ни оригиналом, ни нами. Поэтому в наборе он не только 0 и 1: при стороне 2
// исключающее или даёт 2 и 3, второй номер берётся как «равно нулю», а не как
// «единица минус», и все три группы пишут в поля левой пары.
//
// Второй затвор: байт +0x55 объекта. Снят — пишется только первая группа.
//
// Порядок суммирования: расстояние первой группы MSVC развернул в место
// вызова и сложил иначе, чем это делает 0x004100A0. Разница в младшем бите, и
// слышна она только на неудобных числах.
//
// Опорная длина зажата снизу сотой долей, и сравнение с ней строгое: значение,
// которое не сравнивается, остаётся измеренным. Особые значения в наборе
// доходят до неё через таблицу.

namespace nfs::math {
void NFS_THISCALL WRoadNav_SetControlPos(void* self, void* record,
                                            unsigned char side);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::MakeWritable;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void NFS_THISCALL(void*, void*, unsigned char);

const unsigned kTableSlot = 0x009b38bcu;

Twin<0x180> g_self;
Twin<0x40> g_record;

// Таблица записей по 0x20 байт: у номеров в записи два младших бита, поэтому
// четырёх записей довольно.
alignas(16) unsigned char g_table[0x20 * 4];

void PutTable(unsigned record, unsigned offset, float value) {
    memcpy(g_table + record * 0x20 + offset, &value, sizeof value);
}

int Run(const char* what, unsigned label, unsigned char side) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::WRoadNav_SetControlPos(g_self.Ours(), g_record.Ours(), side);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x0076f140u)(g_self.Theirs(), g_record.Theirs(), side);

    int bad = g_self.Compare(name);
    bad += g_record.Compare(name);
    return bad;
}

// Четыре тройки полей объекта: слева, справа, выход слева, выход справа.
const unsigned kGroups[3][4] = {
    {0xc8u, 0xd4u, 0xe0u, 0xecu},
    {0xf8u, 0x104u, 0x110u, 0x11cu},
    {0x128u, 0x134u, 0x140u, 0x14cu},
};

const float kPoints[][3] = {
    {0.0f, 0.0f, 0.0f},
    {1.0f, 0.0f, 0.0f},
    {0.1f, 0.3f, 0.7f},
    {-0.35f, 0.7f, -0.1f},
    {100.25f, -3.5f, 0.35f},
    // Совпавшие концы: расстояние ноль, и снизу его зажимает сотая доля.
    {0.0f, 0.0f, 0.0f},
    {1e-30f, 1e-30f, 1e-30f},
};
const unsigned kPointCount = sizeof(kPoints) / sizeof(kPoints[0]);

void Prepare(unsigned shift, unsigned char gate, unsigned char flag,
             unsigned char second) {
    g_self.Fill(0x71);
    g_record.Fill(0x71);
    memset(g_table, 0x71, sizeof g_table);

    for (unsigned g = 0; g < 3; ++g) {
        for (unsigned k = 0; k < 4; ++k) {
            const float* point = kPoints[(shift + g * 2u + k) % kPointCount];
            for (unsigned i = 0; i < 3; ++i) {
                g_self.Seed(kGroups[g][k] + i * 4u, point[i]);
            }
        }
    }
    g_self.SeedByte(0x8cu, flag);
    g_self.SeedByte(0x55u, second);

    g_record.SeedByte(0x0bu, gate);
    // Четыре номера, а не два: исключающее или со стороной 2 и 3 берёт слова
    // по +0x04 и +0x06, и без них те прогоны читали бы номер из заливки и
    // уходили за таблицу — сходясь при этом по случайности, потому что
    // таблица у двух сторон одна.
    g_record.SeedShort(0x00u, 1);
    g_record.SeedShort(0x02u, 2);
    g_record.SeedShort(0x04u, 3);
    g_record.SeedShort(0x06u, 0);
    // Что читают оба помощника: слово и три байта, каждый своё.
    g_record.SeedShort(0x0cu, static_cast<short>(0x0100 + shift));
    g_record.SeedByte(0x10u, 0x40u);
    g_record.SeedByte(0x11u, 0xc0u);
    g_record.SeedByte(0x12u, 0x20u);
    g_record.SeedShort(0x0eu, static_cast<short>(0x0080 + shift));
    g_record.SeedByte(0x13u, 0xa0u);
    g_record.SeedByte(0x14u, 0x10u);
    g_record.SeedByte(0x15u, 0xf0u);

    for (unsigned r = 0; r < 4; ++r) {
        const float* point = kPoints[(shift + r) % kPointCount];
        PutTable(r, 0x00u, point[0]);
        PutTable(r, 0x04u, point[1]);
        PutTable(r, 0x08u, point[2]);
    }
}

int LinkedPairsCase() {
    if (!MakeWritable(kTableSlot, 4)) {
        printf("    таблица не открылась на запись\n");
        return 1;
    }
    *reinterpret_cast<unsigned char**>(kTableSlot) = g_table;

    int bad = 0;
    unsigned label = 0;

    static const unsigned char kSides[] = {0u, 1u, 2u, 3u, 0xffu};
    static const unsigned char kFlags[] = {0u, 1u, 0x80u};

    for (unsigned shift = 0; shift < kPointCount; ++shift) {
        for (unsigned s = 0; s < sizeof kSides; ++s) {
            for (unsigned f = 0; f < 3; ++f) {
                Prepare(shift, 0x01u, kFlags[f], 1u);
                bad += Run("пары", label++, kSides[s]);
            }
        }
    }

    // Оба затвора: младший бит записи и байт +0x55 объекта.
    for (unsigned shift = 0; shift < kPointCount; ++shift) {
        for (unsigned s = 0; s < sizeof kSides; ++s) {
            Prepare(shift, 0x00u, 1u, 1u);
            bad += Run("затвор снят", label++, kSides[s]);
            Prepare(shift, 0xfeu, 1u, 1u);
            bad += Run("затвор без младшего бита", label++, kSides[s]);
            Prepare(shift, 0x03u, 1u, 0u);
            bad += Run("вторая группа заперта", label++, kSides[s]);
        }
    }

    // Особые значения по одному на прогон: в таблице и в полях объекта.
    for (unsigned v = 0; v < kValueCount; ++v) {
        for (unsigned r = 0; r < 4; ++r) {
            Prepare(2, 0x01u, 1u, 1u);
            PutTable(r, 0x04u, kValues[v]);
            bad += Run("особое в таблице", label++, 0u);
        }
        for (unsigned g = 0; g < 3; ++g) {
            Prepare(2, 0x01u, 1u, 1u);
            g_self.Seed(kGroups[g][1] + 4u, kValues[v]);
            bad += Run("особое в паре", label++, 0u);
            Prepare(2, 0x01u, 1u, 1u);
            g_self.Seed(kGroups[g][0] + 8u, kValues[v]);
            bad += Run("особое в паре", label++, 1u);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0076f140, "StretchLinkedPairs", LinkedPairsCase);
