#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор восьми табличных листьев из `src/game/ai/legacy/recordbodybyindex.cpp`.
//
// Ни один из них никуда не уходит, поэтому сверяются они целиком. Половина
// работает с глобальными таблицами игры, и это и есть тонкое место стенда:
// таблица у обеих сторон **одна и та же**. Поэтому каждый прогон устроен так —
// разложить вход, позвать нашу, снять снимок, разложить вход заново, позвать
// оригинал, снять снимок, сравнить снимки. Сравнивать состояние после двух
// прогонов подряд нельзя: второй увидел бы след первого.
//
// Указатели-ответы у таких функций тоже общие (они смотрят внутрь одной
// таблицы), поэтому сравниваются как числа, а не как смещения.
//
// Границы гоняются по обе стороны: у трёх из восьми есть верхний предел, и
// набор берёт предел, предел минус один и предел плюс один. У двух предела
// нет вовсе, и это проверяется тем, что обе стороны одинаково пишут туда,
// куда их послали.

namespace nfs::ai {
void* RecordBodyByIndex_425370(unsigned);
}  // namespace nfs::ai

namespace nfs::car {
void* RigidBody_Get(unsigned);
void* SimpleRigidBody_Get(unsigned);
}  // namespace nfs::car

namespace nfs::frontend {
void* NFS_THISCALL ElementWithinCount_5ddb00(void*, unsigned);
void* NFS_THISCALL cFrontendDatabase_GetPlayerCarStable(void*, int);
}  // namespace nfs::frontend

namespace nfs::race {
void NFS_THISCALL StoreGridCell_5dc260(void*, unsigned, unsigned, float);
}  // namespace nfs::race

namespace nfs::world {
void bSetMemoryPoolOverrideInfo(unsigned, void*);
}  // namespace nfs::world

namespace nfs::file {
void AppendPair_64ad40(void*, void*);
}  // namespace nfs::file

namespace {

unsigned char* At(unsigned address) {
    return reinterpret_cast<unsigned char*>(address);
}

// --------------------------------------------------------------------------
// 0x00425370 -- запись по индексу в таблице 0x0092CD18 с шагом 0x60.

int CompareRecordBody(const char* what) {
    using Fn = void*(unsigned);
    Fn* const theirs = reinterpret_cast<Fn*>(0x00425370u);
    int mismatches = 0;

    unsigned char* const table = At(0x0092cd18u);
    void* bodies[4] = {reinterpret_cast<void*>(0x11223344u),
                       reinterpret_cast<void*>(0x55667788u), nullptr,
                       reinterpret_cast<void*>(0x99aabbccu)};
    void* handles[4] = {&bodies[0], &bodies[1], &bodies[2], &bodies[3]};

    for (unsigned index = 0; index < 4; ++index) {
        for (unsigned guard = 0; guard < 2; ++guard) {
            unsigned char* const record = table + index * 0x60u;
            unsigned char saved[0x60];
            memcpy(saved, record, sizeof saved);

            memset(record, 0, sizeof saved);
            *reinterpret_cast<void**>(record + 0x04) = handles[index];
            *reinterpret_cast<unsigned*>(record + 0x0c) = guard;

            void* const ours = nfs::ai::RecordBodyByIndex_425370(index);
            void* const them = theirs(index);
            mismatches +=
                nfs::diff::CompareWords(what, &ours, &them, sizeof ours);

            memcpy(record, saved, sizeof saved);
        }
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x0068BA30 и 0x0068BBE0 -- тело записи по индексу в двух таблицах
// указателей. Различаются только базой и пределом, и предел здесь и
// проверяется.

int CompareEntryBody(const char* what, void* (*ours)(unsigned),
                     unsigned address, unsigned base, unsigned limit) {
    using Fn = void*(unsigned);
    Fn* const theirs = reinterpret_cast<Fn*>(address);
    int mismatches = 0;

    const unsigned probes[] = {0u, 1u, limit - 2u, limit - 1u, limit,
                               limit + 1u, limit + 0x40u};
    unsigned char stand[0x80];
    memset(stand, 0x33, sizeof stand);

    for (unsigned p = 0; p < sizeof probes / sizeof probes[0]; ++p) {
        const unsigned index = probes[p];
        for (unsigned filled = 0; filled < 2; ++filled) {
            // Внутрь таблицы пишем только там, где индекс в неё попадает:
            // выше предела запись легла бы в чужую глобаль.
            void* saved = nullptr;
            void** slot = nullptr;
            if (index < limit) {
                slot = reinterpret_cast<void**>(At(base) + index * 4u);
                saved = *slot;
                *slot = filled != 0 ? static_cast<void*>(stand) : nullptr;
            } else if (filled != 0) {
                continue;
            }

            void* const our = ours(index);
            void* const them = theirs(index);
            mismatches +=
                nfs::diff::CompareWords(what, &our, &them, sizeof our);

            if (slot != nullptr) { *slot = saved; }
        }
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x005DDB00 -- элемент своего массива, огороженный счётчиком перед ним.

int CompareElementWithinCount(const char* what) {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    Fn* const theirs = reinterpret_cast<Fn*>(0x005ddb00u);
    int mismatches = 0;

    unsigned char object[0x200];
    const unsigned counts[] = {0u, 1u, 4u};
    const unsigned probes[] = {0u, 1u, 3u, 4u, 5u, 0x7fffffffu, 0xffffffffu};

    for (unsigned c = 0; c < sizeof counts / sizeof counts[0]; ++c) {
        memset(object, 0x5a, sizeof object);
        *reinterpret_cast<unsigned*>(object + 0xb4) = counts[c];
        for (unsigned k = 0; k < 8; ++k) {
            *reinterpret_cast<unsigned*>(object + 0xb8 + k * 4) =
                0xd0000000u + k;
        }
        for (unsigned p = 0; p < sizeof probes / sizeof probes[0]; ++p) {
            void* const ours = nfs::frontend::ElementWithinCount_5ddb00(
                object, probes[p]);
            void* const them = theirs(object, probes[p]);
            mismatches +=
                nfs::diff::CompareWords(what, &ours, &them, sizeof ours);
        }
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x004061B0 -- один из двух слотов, и предел здесь знаковый. Пустой слот
// оригинал не сторожит и отвечает 0x414; набор это и проверяет.

int ComparePairedBody(const char* what) {
    using Fn = void* NFS_THISCALL(void*, int);
    Fn* const theirs = reinterpret_cast<Fn*>(0x004061b0u);
    int mismatches = 0;

    unsigned char object[0x40];
    const int probes[] = {-2, -1, 0, 1, 2, 3, 0x7fffffff,
                          static_cast<int>(0x80000000u)};
    const unsigned slots[][2] = {{0x00100000u, 0x00200000u},
                                 {0u, 0x00200000u},
                                 {0u, 0u}};

    for (unsigned s = 0; s < sizeof slots / sizeof slots[0]; ++s) {
        memset(object, 0x5a, sizeof object);
        *reinterpret_cast<unsigned*>(object + 0x10) = slots[s][0];
        *reinterpret_cast<unsigned*>(object + 0x14) = slots[s][1];
        for (unsigned p = 0; p < sizeof probes / sizeof probes[0]; ++p) {
            void* const ours =
                nfs::frontend::cFrontendDatabase_GetPlayerCarStable(object, probes[p]);
            void* const them = theirs(object, probes[p]);
            mismatches +=
                nfs::diff::CompareWords(what, &ours, &them, sizeof ours);
        }
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x005DC260 -- ячейка сетки шириной шестнадцать внутри объекта. Ни строка,
// ни столбец не проверяются, поэтому набор нарочно ходит за шестнадцатый
// столбец: обе стороны обязаны положить значение в одно и то же место.

int CompareStoreGridCell(const char* what) {
    using Fn = void NFS_THISCALL(void*, unsigned, unsigned, float);
    Fn* const theirs = reinterpret_cast<Fn*>(0x005dc260u);
    int mismatches = 0;

    const unsigned kSize = 0x19bc + 24 * 16 * 4;
    static unsigned char ours[0x19bc + 24 * 16 * 4];
    static unsigned char them[0x19bc + 24 * 16 * 4];

    const float values[] = {0.0f, -0.0f, 1.5f, nfs::diff::kNaN,
                            nfs::diff::kInf};
    for (unsigned row = 0; row < 4; ++row) {
        for (unsigned column = 0; column < 20; ++column) {
            for (unsigned v = 0; v < sizeof values / sizeof values[0]; ++v) {
                memset(ours, 0x77, kSize);
                memset(them, 0x77, kSize);
                nfs::race::StoreGridCell_5dc260(ours, row, column,
                                                   values[v]);
                theirs(them, row, column, values[v]);
                mismatches +=
                    nfs::diff::CompareWords(what, ours, them, kSize);
            }
        }
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x00460A50 -- запись в глобальную таблицу двенадцатибайтовых записей.
// Первое слово записи оригинал не трогает, и снимок берётся со всей записи
// именно поэтому.

int CompareBindSlot(const char* what) {
    using Fn = void(unsigned, void*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x00460a50u);
    int mismatches = 0;

    unsigned char* const table = At(0x0090de48u);
    void* const values[] = {nullptr, reinterpret_cast<void*>(0xdeadbeefu),
                            reinterpret_cast<void*>(0x1u)};

    for (unsigned index = 0; index < 4; ++index) {
        for (unsigned v = 0; v < sizeof values / sizeof values[0]; ++v) {
            unsigned char* const record = table + index * 12u;
            unsigned char saved[12];
            unsigned char ourShot[12];
            unsigned char theirShot[12];
            memcpy(saved, record, sizeof saved);

            memset(record, 0xa5, sizeof saved);
            nfs::world::bSetMemoryPoolOverrideInfo(index, values[v]);
            memcpy(ourShot, record, sizeof ourShot);

            memset(record, 0xa5, sizeof saved);
            theirs(index, values[v]);
            memcpy(theirShot, record, sizeof theirShot);

            memcpy(record, saved, sizeof saved);
            mismatches += nfs::diff::CompareWords(what, ourShot, theirShot,
                                                  sizeof ourShot);
        }
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x0064AD40 -- добавление пары в глобальный массив без всякой проверки на
// место. Сверяется и сам массив, и счётчик, и проверяется, что счётчик
// действительно двигает точку записи: пары кладутся подряд.

int CompareAppendPair(const char* what) {
    using Fn = void(void*, void*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x0064ad40u);
    int mismatches = 0;

    unsigned* const count = reinterpret_cast<unsigned*>(At(0x0092585cu));
    unsigned char* const array = At(0x00925688u);
    const unsigned kShot = 0x40;

    const unsigned starts[] = {0u, 1u, 5u};
    for (unsigned s = 0; s < sizeof starts / sizeof starts[0]; ++s) {
        const unsigned savedCount = *count;
        unsigned char saved[kShot];
        unsigned char ourShot[kShot];
        unsigned char theirShot[kShot];
        unsigned ourCount = 0;
        unsigned theirCount = 0;
        memcpy(saved, array, sizeof saved);

        memset(array, 0x11, sizeof saved);
        *count = starts[s];
        nfs::file::AppendPair_64ad40(reinterpret_cast<void*>(0xaaaa0001u),
                                        reinterpret_cast<void*>(0xbbbb0001u));
        nfs::file::AppendPair_64ad40(reinterpret_cast<void*>(0xaaaa0002u),
                                        nullptr);
        memcpy(ourShot, array, sizeof ourShot);
        ourCount = *count;

        memset(array, 0x11, sizeof saved);
        *count = starts[s];
        theirs(reinterpret_cast<void*>(0xaaaa0001u),
               reinterpret_cast<void*>(0xbbbb0001u));
        theirs(reinterpret_cast<void*>(0xaaaa0002u), nullptr);
        memcpy(theirShot, array, sizeof theirShot);
        theirCount = *count;

        memcpy(array, saved, sizeof saved);
        *count = savedCount;

        mismatches +=
            nfs::diff::CompareWords(what, ourShot, theirShot, sizeof ourShot);
        mismatches += nfs::diff::CompareWords(what, &ourCount, &theirCount,
                                              sizeof ourCount);
    }
    return mismatches;
}

int TableLeavesCase() {
    int mismatches = 0;
    mismatches += CompareRecordBody("RecordBodyByIndex_425370");
    mismatches += CompareEntryBody("RigidBody_Get",
                                   nfs::car::RigidBody_Get,
                                   0x0068ba30u, 0x009376c8u, 0x40u);
    mismatches += CompareEntryBody("SimpleRigidBody_Get",
                                   nfs::car::SimpleRigidBody_Get,
                                   0x0068bbe0u, 0x00937548u, 0x60u);
    mismatches += CompareElementWithinCount("ElementWithinCount_5ddb00");
    mismatches += ComparePairedBody("cFrontendDatabase_GetPlayerCarStable");
    mismatches += CompareStoreGridCell("StoreGridCell_5dc260");
    mismatches += CompareBindSlot("bSetMemoryPoolOverrideInfo");
    mismatches += CompareAppendPair("AppendPair_64ad40");
    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x00425370, "TableLeaves_425370", TableLeavesCase);
