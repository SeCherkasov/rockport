#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00503830 — две отметки, положенные в список отладочной отрисовки.
//
// Здесь всё иначе, чем в прочих разборах математики: у тела нет ни аргументов,
// ни объекта. Оно читает четыре глобали, пишет в две области образа и этим
// исчерпывается. Пары блоков `Twin` тут поэтому нет и быть не может — адрес у
// приёмника один на обе стороны, — и сверка идёт по очереди: посадить, позвать
// нашу, снять отпечаток, посадить то же самое заново, позвать оригинал, снять
// второй отпечаток и сравнить их между собой.
//
// Три указателя-глобали наведены на буферы самого стенда: владелец направления
// (0x009B392C), опора (0x00919690) и второй источник (0x00916054). Ноль в
// последнем — законный вход, и он в наборе есть: тело обязано выйти, не тронув
// ни счётчика, ни списка.
//
// Счётчик 0x00916018 берётся в наборе пятью значениями, и три из них выбраны
// границей: 0x31 пускает первую отметку и запирает вторую, 0x32 запирает обе,
// 0x30 пускает обе последними. Сравнение с пределом идёт на неравенство, а не
// на «меньше», поэтому счётчик выше предела списка тело не остановит — такое
// значение в наборе тоже есть, и обе стороны обязаны выйти за список
// одинаково.
//
// Обратной величине длины повезло меньше всех: оригинал держит её на стеке
// сопроцессора для первой составляющей каждой тройки и сбрасывает в четыре
// байта для остальных пяти. Слышно это только на неудобных числах, и они здесь
// десятичные.

namespace nfs::math {
void PlotAnchorMarks();
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::MakeWritable;
using nfs::diff::ResetCoprocessor;

using Fn = void();

const unsigned kSecondSlot = 0x00916054u;
const unsigned kOwnerSlot = 0x009b392cu;
const unsigned kAnchorSlot = 0x00919690u;
const unsigned kCountSlot = 0x00916018u;
const unsigned kList = 0x00916a78u;
const unsigned kListBytes = 0x32u * 0x30u;
const unsigned kColours = 0x00915aa8u;
const unsigned kColourBytes = 0x32u * 4u;

// Буферы, на которые наводятся указатели-глобали. Размеры взяты по самому
// дальнему читаемому полю: +0x178 у владельца, +0x48 у опоры, +0x28 у второго.
alignas(16) unsigned char g_owner[0x200];
alignas(16) unsigned char g_anchor[0x80];
alignas(16) unsigned char g_second[0x40];

// Отпечатки списка, таблицы цветов и счётчика.
unsigned char g_ours[kListBytes + kColourBytes + 4];
unsigned char g_theirs[sizeof g_ours];

void Put(unsigned char* base, unsigned offset, float value) {
    memcpy(base + offset, &value, sizeof value);
}

void Poke(unsigned address, unsigned value) {
    *reinterpret_cast<unsigned*>(address) = value;
}

void Seat(unsigned count, bool haveSecond) {
    memset(reinterpret_cast<void*>(kList), 0x5c, kListBytes);
    memset(reinterpret_cast<void*>(kColours), 0x5c, kColourBytes);
    Poke(kCountSlot, count);
    Poke(kOwnerSlot, reinterpret_cast<unsigned>(g_owner));
    Poke(kAnchorSlot, reinterpret_cast<unsigned>(g_anchor));
    Poke(kSecondSlot, haveSecond ? reinterpret_cast<unsigned>(g_second) : 0u);
}

void Take(unsigned char* into) {
    memcpy(into, reinterpret_cast<void*>(kList), kListBytes);
    memcpy(into + kListBytes, reinterpret_cast<void*>(kColours), kColourBytes);
    memcpy(into + kListBytes + kColourBytes,
           reinterpret_cast<void*>(kCountSlot), 4);
}

int Run(const char* what, unsigned label, unsigned count, bool haveSecond) {
    Seat(count, haveSecond);
    ResetCoprocessor();
    nfs::math::PlotAnchorMarks();
    Take(g_ours);

    Seat(count, haveSecond);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x00503830u)();
    Take(g_theirs);

    int bad = 0;
    for (unsigned i = 0; i < sizeof g_ours; i += 4) {
        unsigned ours = 0;
        unsigned theirs = 0;
        memcpy(&ours, g_ours + i, 4);
        memcpy(&theirs, g_theirs + i, 4);
        if (ours == theirs) { continue; }
        if (bad == 0) { printf("    %s[%u]:\n", what, label); }
        const char* where = "список";
        unsigned offset = i;
        if (i >= kListBytes + kColourBytes) {
            where = "счётчик";
            offset = 0;
        } else if (i >= kListBytes) {
            where = "цвет";
            offset = i - kListBytes;
        }
        printf("      %s +0x%03x  оригинал %08x   наша %08x\n", where, offset,
               theirs, ours);
        ++bad;
        if (bad >= 8) { break; }
    }
    return bad;
}

// Направления: единичные по осям, десятичные, ненормированные, нулевое.
const float kDirections[][3] = {
    {1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f},
    {0.6f, 0.8f, 0.0f},
    {0.1f, 0.3f, 0.7f},
    {3.0f, 4.0f, 5.0f},
    {-0.35f, 0.7f, -0.1f},
    {0.0f, 0.0f, 0.0f},
    {1e-30f, 1e-30f, 1e-30f},
};
const unsigned kDirectionCount = sizeof(kDirections) / sizeof(kDirections[0]);

const float kPlaces[][3] = {
    {0.0f, 0.0f, 0.0f},
    {100.25f, -3.5f, 0.35f},
    {0.7f, 0.1f, 0.3f},
};
const unsigned kPlaceCount = sizeof(kPlaces) / sizeof(kPlaces[0]);

const unsigned kCounts[] = {0u, 1u, 0x30u, 0x31u, 0x32u, 0x33u};
const unsigned kCountCount = sizeof(kCounts) / sizeof(kCounts[0]);

void Prepare(unsigned direction, unsigned place, unsigned other) {
    memset(g_owner, 0x5c, sizeof g_owner);
    memset(g_anchor, 0x5c, sizeof g_anchor);
    memset(g_second, 0x5c, sizeof g_second);
    Put(g_owner, 0x170, kDirections[direction][0]);
    Put(g_owner, 0x174, kDirections[direction][1]);
    Put(g_owner, 0x178, kDirections[direction][2]);
    Put(g_anchor, 0x40, kPlaces[place][0]);
    Put(g_anchor, 0x44, kPlaces[place][1]);
    Put(g_anchor, 0x48, kPlaces[place][2]);
    Put(g_second, 0x20, kDirections[other][0]);
    Put(g_second, 0x24, kDirections[other][1]);
    Put(g_second, 0x28, kDirections[other][2]);
}

int AnchorMarksCase() {
    if (!MakeWritable(kList, kListBytes) ||
        !MakeWritable(kColours, kColourBytes) ||
        !MakeWritable(kCountSlot, 4) || !MakeWritable(kOwnerSlot, 4) ||
        !MakeWritable(kAnchorSlot, 4) || !MakeWritable(kSecondSlot, 4)) {
        printf("    глобали не открылись на запись\n");
        return 1;
    }

    int bad = 0;
    unsigned label = 0;

    for (unsigned d = 0; d < kDirectionCount; ++d) {
        for (unsigned o = 0; o < kDirectionCount; ++o) {
            for (unsigned c = 0; c < kCountCount; ++c) {
                Prepare(d, 1, o);
                bad += Run("отметка", label++, kCounts[c], true);
            }
        }
    }

    for (unsigned d = 0; d < kDirectionCount; ++d) {
        for (unsigned p = 0; p < kPlaceCount; ++p) {
            Prepare(d, p, (d + 3) % kDirectionCount);
            bad += Run("опора", label++, 0u, true);
            Prepare(d, p, (d + 3) % kDirectionCount);
            bad += Run("опора", label++, 0x31u, true);
        }
    }

    // Второго источника нет: тело обязано выйти, не тронув ничего.
    for (unsigned c = 0; c < kCountCount; ++c) {
        Prepare(3, 1, 0);
        bad += Run("без второго", label++, kCounts[c], false);
    }

    // Особые значения по одному на прогон: составляющие обоих направлений и
    // опоры.
    static const unsigned kOwnerCells[] = {0x170u, 0x174u, 0x178u};
    static const unsigned kAnchorCells[] = {0x40u, 0x44u, 0x48u};
    static const unsigned kSecondCells[] = {0x20u, 0x24u, 0x28u};
    for (unsigned k = 0; k < 3; ++k) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(3, 1, 5);
            Put(g_owner, kOwnerCells[k], kValues[v]);
            bad += Run("особое направление", label++, 0u, true);
            Prepare(3, 1, 5);
            Put(g_anchor, kAnchorCells[k], kValues[v]);
            bad += Run("особая опора", label++, 0u, true);
            Prepare(3, 1, 5);
            Put(g_second, kSecondCells[k], kValues[v]);
            bad += Run("особый второй", label++, 0u, true);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00503830, "PlotAnchorMarks", AnchorMarksCase);
