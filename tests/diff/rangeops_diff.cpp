#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для src/game/stl/legacy/rangeops.cpp.
//
// Двадцать четыре алгоритма на сто восемьдесят три адреса — это самый большой
// разброс «одна наша реализация, много адресов оригинала» во всём дереве, и
// утверждение «во всех этих местах лежит одно и то же» сделано чтением. Цена
// ошибки — подмена, поставленная не на ту функцию, поэтому проверяется КАЖДЫЙ
// адрес, а не один на семейство.
//
// Ничего здесь не выделяет память и никуда не уходит: данные разбор подбирает
// сам, обе стороны работают на своих буферах. Отсюда и способ сравнения
// указателей: сами значения у двух сторон законно разные, сравнивается
// СМЕЩЕНИЕ от начала буфера и отдельно — ноль ли ответ. Второе не косметика:
// FillNPairs при нулевом счёте возвращает у оригинала ноль, а не то, что ему
// дали, и увидеть это можно только так.

namespace nfs::stl {

struct Pair {
    unsigned key;
    unsigned value;
};

Pair* CopyPairs(const Pair* first, const Pair* last, Pair* out);
Pair** LowerBound8(Pair** result, Pair* first, Pair* last,
                   const unsigned* wanted);
Pair** UpperBound8(Pair** result, Pair* first, Pair* last,
                   const unsigned* wanted);
Pair* SwapPairs(Pair* left, Pair* right);
unsigned* SwapWords(unsigned* left, unsigned* right);
unsigned PushHeap8(Pair* first, int hole, int top, unsigned key,
                   unsigned value);
Pair* Median3Pairs(Pair* first, Pair* middle, Pair* last);
int NFS_THISCALL LessFirstWord(const unsigned* self, const unsigned* other);
bool NFS_THISCALL EmptyRange4(const unsigned* self);
unsigned** FindInChain(unsigned** result, unsigned* first,
                       const unsigned* last, const unsigned* wanted);
Pair* FillNPairs(Pair* dest, unsigned count, const Pair* value);
Pair* FillPairs(Pair* first, Pair* last, const Pair* value);
Pair* CopyPairsUnchecked(const Pair* first, const Pair* last, Pair* dest);
Pair* CopyBackwardPairs(const Pair* first, const Pair* last, Pair* dest_last);
Pair* RemoveCopyPairs(const Pair* first, const Pair* last, Pair* dest,
                      const unsigned* value);
unsigned* StoreIfNotNull(unsigned* dest, const unsigned* value);
void* NFS_THISCALL IconPanel_GetHead(void* const* self);
void* NFS_THISCALL BlockOfPointer(void* data);
Pair** NFS_THISCALL ErasePair(void* self, Pair** result, Pair* pos);
void NFS_THISCALL UnlinkAndPoison(void* self, unsigned* node);
void PushHeap4(unsigned* first, int hole, int top, unsigned value);
Pair* LowerBound8Direct(Pair* first, Pair* last, const unsigned* wanted);
int NFS_STDCALL LessThroughPointers(const unsigned* left,
                                    const unsigned* right);
template <unsigned Count>
unsigned* SwapBlocks(unsigned* first, unsigned* second);

}  // namespace nfs::stl

namespace {

using nfs::stl::Pair;

// Слова, которыми набиваются буферы. Ноль и старший бит здесь не для красоты:
// сравнение ключей у оригинала беззнаковое, а `sbb eax,eax; neg eax` читается
// как знаковое ровно так же — на 0x80000000 эти два прочтения расходятся.
const unsigned kWords[] = {
    0u, 1u, 2u, 5u, 0x80000000u, 0xffffffffu, 0x7fffffffu, 3u,
};
constexpr unsigned kWordCount = sizeof kWords / sizeof kWords[0];

unsigned Word(unsigned seed) { return kWords[seed % kWordCount]; }

// Отсортированный по ключу набор — для двух двоичных поисков.
void FillSorted(Pair* out, unsigned count, unsigned seed) {
    for (unsigned index = 0; index < count; ++index) {
        out[index].key = index * 2u + (seed % 2u);
        out[index].value = 0xa0000000u + index;
    }
}

void FillPlain(Pair* out, unsigned count, unsigned seed) {
    for (unsigned index = 0; index < count; ++index) {
        out[index].key = Word(seed + index);
        out[index].value = 0xb0000000u + index;
    }
}

// Ответ-указатель: у двух сторон свои буферы, поэтому сравнивается смещение и
// отдельно — ноль ли ответ.
int SamePointer(const char* what, unsigned address,
                const void* ours, const void* oursBase,
                const void* theirs, const void* theirsBase) {
    if (ours == nullptr || theirs == nullptr) {
        if ((ours == nullptr) == (theirs == nullptr)) { return 0; }
        printf("    0x%08x %s: оригинал вернул %s, наша %s\n", address, what,
               theirs == nullptr ? "ноль" : "указатель",
               ours == nullptr ? "ноль" : "указатель");
        return 1;
    }
    const long oursOff =
        static_cast<const char*>(ours) - static_cast<const char*>(oursBase);
    const long theirsOff =
        static_cast<const char*>(theirs) - static_cast<const char*>(theirsBase);
    if (oursOff == theirsOff) { return 0; }
    printf("    0x%08x %s: оригинал сместился на %ld, наша на %ld\n", address,
           what, theirsOff, oursOff);
    return 1;
}

// Связь узла: у неё два разных смысла. Пока она показывает внутрь буфера —
// это указатель, и сравнивать его надо смещением, потому что буферы у двух
// сторон свои. После изъятия там лежит 0xABADCAFE, и это уже не указатель, а
// метка, которую надо сравнивать словом. Разбор различает их по тому, попадает
// ли значение в буфер, и расходится, если стороны попали по-разному.
int SameLink(const char* what, unsigned address, unsigned ours,
             const void* oursBase, unsigned theirs, const void* theirsBase,
             unsigned bytes) {
    const unsigned oursIn = ours - reinterpret_cast<unsigned>(oursBase);
    const unsigned theirsIn = theirs - reinterpret_cast<unsigned>(theirsBase);
    if ((oursIn < bytes) != (theirsIn < bytes)) {
        printf("    0x%08x %s: оригинал %s, наша %s\n", address, what,
               theirsIn < bytes ? "указатель" : "метка",
               oursIn < bytes ? "указатель" : "метка");
        return 1;
    }
    if (oursIn < bytes) {
        if (oursIn == theirsIn) { return 0; }
        printf("    0x%08x %s: оригинал сместился на %u, наша на %u\n",
               address, what, theirsIn, oursIn);
        return 1;
    }
    if (ours == theirs) { return 0; }
    printf("    0x%08x %s: оригинал %08x, наша %08x\n", address, what, theirs,
           ours);
    return 1;
}

int SameWord(const char* what, unsigned address, unsigned ours,
             unsigned theirs) {
    if (ours == theirs) { return 0; }
    printf("    0x%08x %s: оригинал %08x, наша %08x\n", address, what, theirs,
           ours);
    return 1;
}

int SameBytes(const char* what, unsigned address, const void* ours,
              const void* theirs, unsigned bytes) {
    if (memcmp(ours, theirs, bytes) == 0) { return 0; }
    char label[64];
    snprintf(label, sizeof label, "0x%08x %s", address, what);
    return nfs::diff::CompareWords(label, ours, theirs, bytes);
}

// --- std::copy -------------------------------------------------------------

const unsigned kCopyPairs[] = {
    0x004b8180, 0x00500910, 0x00504b70, 0x005cdcc0, 0x005d1770, 0x005d17a0,
    0x005d17d0, 0x005d1800, 0x0066f560, 0x00676a00, 0x006ddaa0, 0x00706c90,
};

int CopyPairsCase() {
    using Fn = Pair*(const Pair*, const Pair*, Pair*);
    int bad = 0;
    for (unsigned address : kCopyPairs) {
        for (unsigned count = 0; count <= 4; ++count) {
            Pair source[4];
            Pair ours[8];
            Pair theirs[8];
            FillPlain(source, 4, count);
            memset(ours, 0xcd, sizeof ours);
            memcpy(theirs, ours, sizeof theirs);

            char what[48];
            snprintf(what, sizeof what, "%u элементов", count);
            Pair* const oursBack =
                nfs::stl::CopyPairs(source, source + count, ours);
            Pair* const theirsBack = nfs::OriginalAt<Fn>(address)(
                source, source + count, theirs);
            bad += SameBytes(what, address, ours, theirs, sizeof ours);
            bad += SamePointer(what, address, oursBack, ours, theirsBack,
                               theirs);
        }

        // Пустой диапазон с нулевым назначением — единственный законный способ
        // позвать эту копию с нулём: непустой пишет мимо, и это тоже её
        // поведение, но проверять его негде.
        Pair source[1];
        FillPlain(source, 1, 0);
        Pair* const oursBack = nfs::stl::CopyPairs(source, source, nullptr);
        Pair* const theirsBack =
            nfs::OriginalAt<Fn>(address)(source, source, nullptr);
        bad += SamePointer("пусто в ноль", address, oursBack, nullptr,
                           theirsBack, nullptr);
    }
    return bad;
}

// --- два двоичных поиска ---------------------------------------------------

const unsigned kLowerBound8[] = {
    0x004c9990, 0x004c99e0, 0x005084c0, 0x005d49f0,
    0x005d4a40, 0x005d4a90, 0x0067de10,
};

const unsigned kUpperBound8[] = {
    0x004c9940, 0x00508510, 0x005d49a0, 0x0067ddc0,
};

int BoundCase(const unsigned* addresses, unsigned addressCount, bool lower) {
    using Fn = Pair**(Pair**, Pair*, Pair*, const unsigned*);
    int bad = 0;
    for (unsigned index = 0; index < addressCount; ++index) {
        const unsigned address = addresses[index];
        for (unsigned count = 0; count <= 6; ++count) {
            Pair table[6];
            FillSorted(table, count, count);
            // Ключи в таблице — 0,2,4,…: искомое берётся и по ним, и между.
            for (unsigned key = 0; key <= 2 * count + 1; ++key) {
                Pair* oursSlot = nullptr;
                Pair* theirsSlot = nullptr;
                char what[64];
                snprintf(what, sizeof what, "%u элементов, ключ %u", count,
                         key);

                Pair** const oursBack =
                    lower ? nfs::stl::LowerBound8(&oursSlot, table,
                                                  table + count, &key)
                          : nfs::stl::UpperBound8(&oursSlot, table,
                                                  table + count, &key);
                Pair** const theirsBack = nfs::OriginalAt<Fn>(address)(
                    &theirsSlot, table, table + count, &key);

                bad += SamePointer(what, address, oursSlot, table, theirsSlot,
                                   table);
                bad += SamePointer(what, address, oursBack, &oursSlot,
                                   theirsBack, &theirsSlot);
            }
        }
    }
    return bad;
}

int LowerBound8Case() {
    return BoundCase(kLowerBound8,
                     sizeof kLowerBound8 / sizeof kLowerBound8[0], true);
}

int UpperBound8Case() {
    return BoundCase(kUpperBound8,
                     sizeof kUpperBound8 / sizeof kUpperBound8[0], false);
}

// --- обмены ----------------------------------------------------------------

const unsigned kSwapPairs[] = {
    0x00453610, 0x00455640, 0x004b8610, 0x004c1a80, 0x005cdfe0, 0x005ce010,
    0x005d18f0, 0x005d1920, 0x005e22c0, 0x005e7cb0, 0x006cecf0, 0x006da130,
};

int SwapPairsCase() {
    using Fn = Pair*(Pair*, Pair*);
    int bad = 0;
    for (unsigned address : kSwapPairs) {
        Pair ours[2];
        Pair theirs[2];
        FillPlain(ours, 2, 1);
        memcpy(theirs, ours, sizeof theirs);

        Pair* const oursBack = nfs::stl::SwapPairs(ours, ours + 1);
        Pair* const theirsBack =
            nfs::OriginalAt<Fn>(address)(theirs, theirs + 1);
        bad += SameBytes("обмен", address, ours, theirs, sizeof ours);
        bad += SamePointer("обмен", address, oursBack, ours, theirsBack,
                           theirs);

        // На месте: обе стороны — один и тот же элемент.
        Pair oursSelf[1];
        Pair theirsSelf[1];
        FillPlain(oursSelf, 1, 2);
        memcpy(theirsSelf, oursSelf, sizeof theirsSelf);
        nfs::stl::SwapPairs(oursSelf, oursSelf);
        nfs::OriginalAt<Fn>(address)(theirsSelf, theirsSelf);
        bad += SameBytes("сам с собой", address, oursSelf, theirsSelf,
                         sizeof oursSelf);
    }
    return bad;
}

const unsigned kSwapWords[] = {
    0x004e4d00, 0x004eb4d0, 0x005e1a10, 0x005e2300, 0x005e7ce0,
    0x0066f9f0, 0x00676bd0, 0x00703f20, 0x00703fa0, 0x00706fb0,
    0x00707010, 0x007265b0, 0x0072b670,
};

int SwapWordsCase() {
    using Fn = unsigned*(unsigned*, unsigned*);
    int bad = 0;
    for (unsigned address : kSwapWords) {
        unsigned ours[2] = {Word(1), Word(4)};
        unsigned theirs[2] = {ours[0], ours[1]};

        unsigned* const oursBack = nfs::stl::SwapWords(ours, ours + 1);
        unsigned* const theirsBack =
            nfs::OriginalAt<Fn>(address)(theirs, theirs + 1);
        bad += SameBytes("обмен", address, ours, theirs, sizeof ours);
        bad += SamePointer("обмен", address, oursBack, ours, theirsBack,
                           theirs);

        unsigned oursSelf[1] = {Word(3)};
        unsigned theirsSelf[1] = {oursSelf[0]};
        nfs::stl::SwapWords(oursSelf, oursSelf);
        nfs::OriginalAt<Fn>(address)(theirsSelf, theirsSelf);
        bad += SameBytes("сам с собой", address, oursSelf, theirsSelf,
                         sizeof oursSelf);
    }
    return bad;
}

const unsigned kSwapBlocks12[] = {0x00695e90, 0x006a6b00};
const unsigned kSwapBlocks11[] = {0x00703f50, 0x00706fd0};

int SwapBlocksCase() {
    using Fn = unsigned*(unsigned*, unsigned*);
    int bad = 0;
    for (unsigned address : kSwapBlocks12) {
        unsigned ours[24];
        unsigned theirs[24];
        for (unsigned i = 0; i < 24; ++i) { ours[i] = 0xc0000000u + i; }
        memcpy(theirs, ours, sizeof theirs);
        unsigned* const oursBack =
            nfs::stl::SwapBlocks<0xcu>(ours, ours + 12);
        unsigned* const theirsBack =
            nfs::OriginalAt<Fn>(address)(theirs, theirs + 12);
        bad += SameBytes("двенадцать слов", address, ours, theirs,
                         sizeof ours);
        bad += SamePointer("двенадцать слов", address, oursBack, ours,
                           theirsBack, theirs);
    }
    for (unsigned address : kSwapBlocks11) {
        unsigned ours[22];
        unsigned theirs[22];
        for (unsigned i = 0; i < 22; ++i) { ours[i] = 0xd0000000u + i; }
        memcpy(theirs, ours, sizeof theirs);
        unsigned* const oursBack =
            nfs::stl::SwapBlocks<0xbu>(ours, ours + 11);
        unsigned* const theirsBack =
            nfs::OriginalAt<Fn>(address)(theirs, theirs + 11);
        bad += SameBytes("одиннадцать слов", address, ours, theirs,
                         sizeof ours);
        bad += SamePointer("одиннадцать слов", address, oursBack, ours,
                           theirsBack, theirs);
    }
    return bad;
}

// --- куча ------------------------------------------------------------------

const unsigned kPushHeap8[] = {
    0x00453640, 0x004c1b30, 0x005d1a60, 0x005d1bb0, 0x005e2330,
};

int PushHeap8Case() {
    using Fn = unsigned(Pair*, int, int, unsigned, unsigned);
    int bad = 0;
    for (unsigned address : kPushHeap8) {
        for (int hole = 0; hole < 7; ++hole) {
            for (unsigned seed = 0; seed < 4; ++seed) {
                Pair ours[8];
                Pair theirs[8];
                // Убывающие ключи: куча, в которую всплытие идёт до самого
                // верха при большом ключе и стоит на месте при малом.
                for (unsigned i = 0; i < 8; ++i) {
                    ours[i].key = 100u - i * 10u;
                    ours[i].value = 0xe0000000u + i;
                }
                memcpy(theirs, ours, sizeof theirs);

                const unsigned key = seed == 0 ? 0u
                                   : seed == 1 ? 55u
                                   : seed == 2 ? 1000u
                                               : 0x80000000u;
                char what[64];
                snprintf(what, sizeof what, "дырка %d, ключ %u", hole, key);

                const unsigned oursBack =
                    nfs::stl::PushHeap8(ours, hole, 0, key, 0xf1f2f3f4u);
                const unsigned theirsBack = nfs::OriginalAt<Fn>(address)(
                    theirs, hole, 0, key, 0xf1f2f3f4u);
                bad += SameBytes(what, address, ours, theirs, sizeof ours);
                bad += SameWord(what, address, oursBack, theirsBack);
            }
        }
    }
    return bad;
}

const unsigned kPushHeap4[] = {0x005e2440, 0x005e2490};

int PushHeap4Case() {
    using Fn = void(unsigned*, int, int, unsigned);
    int bad = 0;
    for (unsigned address : kPushHeap4) {
        for (int hole = 0; hole < 7; ++hole) {
            for (unsigned seed = 0; seed < 3; ++seed) {
                unsigned ours[8];
                unsigned theirs[8];
                for (unsigned i = 0; i < 8; ++i) { ours[i] = 100u - i * 10u; }
                memcpy(theirs, ours, sizeof theirs);

                const unsigned value =
                    seed == 0 ? 0u : seed == 1 ? 55u : 1000u;
                char what[64];
                snprintf(what, sizeof what, "дырка %d, значение %u", hole,
                         value);

                nfs::stl::PushHeap4(ours, hole, 0, value);
                nfs::OriginalAt<Fn>(address)(theirs, hole, 0, value);
                bad += SameBytes(what, address, ours, theirs, sizeof ours);
            }
        }
    }
    return bad;
}

const unsigned kMedian3[] = {0x004c1ad0, 0x005d1970, 0x005d19d0, 0x005e7d00};

int Median3Case() {
    using Fn = Pair*(Pair*, Pair*, Pair*);
    int bad = 0;
    for (unsigned address : kMedian3) {
        // Все шесть порядков трёх различных ключей плюс равные.
        static const unsigned kOrders[][3] = {
            {1, 2, 3}, {1, 3, 2}, {2, 1, 3}, {2, 3, 1},
            {3, 1, 2}, {3, 2, 1}, {2, 2, 2}, {1, 1, 2},
            {0x80000000u, 1u, 2u},
        };
        for (const auto& order : kOrders) {
            Pair ours[3];
            Pair theirs[3];
            for (unsigned i = 0; i < 3; ++i) {
                ours[i].key = order[i];
                ours[i].value = 0x11110000u + i;
            }
            memcpy(theirs, ours, sizeof theirs);

            char what[64];
            snprintf(what, sizeof what, "%u %u %u", order[0], order[1],
                     order[2]);
            Pair* const oursBack =
                nfs::stl::Median3Pairs(ours, ours + 1, ours + 2);
            Pair* const theirsBack =
                nfs::OriginalAt<Fn>(address)(theirs, theirs + 1, theirs + 2);
            bad += SameBytes(what, address, ours, theirs, sizeof ours);
            bad += SamePointer(what, address, oursBack, ours, theirsBack,
                               theirs);
        }
    }
    return bad;
}

// --- сравнения -------------------------------------------------------------

const unsigned kLessFirstWord[] = {
    0x004ab080, 0x004b82b0, 0x004fdf30, 0x005c5c20, 0x005c5c60,
    0x005c7560, 0x005c7630, 0x005cbbe0, 0x005ccd50, 0x005cdd90,
    0x005cddf0, 0x005cde10, 0x005da930, 0x0061fe20, 0x0066a680,
    0x006e8ca0, 0x007024c0, 0x00703c10, 0x00703c30, 0x00703c50,
};

int LessFirstWordCase() {
    using Fn = int NFS_THISCALL(const unsigned*, const unsigned*);
    int bad = 0;
    for (unsigned address : kLessFirstWord) {
        for (unsigned left = 0; left < kWordCount; ++left) {
            for (unsigned right = 0; right < kWordCount; ++right) {
                const unsigned a = kWords[left];
                const unsigned b = kWords[right];
                char what[64];
                snprintf(what, sizeof what, "%08x против %08x", a, b);
                bad += SameWord(
                    what, address,
                    static_cast<unsigned>(nfs::stl::LessFirstWord(&a, &b)),
                    static_cast<unsigned>(
                        nfs::OriginalAt<Fn>(address)(&a, &b)));
            }
        }
    }
    return bad;
}

const unsigned kLessThroughPointers[] = {
    0x00452e70, 0x004fff70, 0x00577e60, 0x005df000,
    0x006291b0, 0x00655170, 0x0073f7c0,
};

int LessThroughPointersCase() {
    using Fn = int NFS_STDCALL(const unsigned*, const unsigned*);
    int bad = 0;
    for (unsigned address : kLessThroughPointers) {
        for (unsigned left = 0; left < kWordCount; ++left) {
            for (unsigned right = 0; right < kWordCount; ++right) {
                const unsigned a = kWords[left];
                const unsigned b = kWords[right];
                char what[64];
                snprintf(what, sizeof what, "%08x против %08x", a, b);
                bad += SameWord(what, address,
                                static_cast<unsigned>(
                                    nfs::stl::LessThroughPointers(&a, &b)),
                                static_cast<unsigned>(
                                    nfs::OriginalAt<Fn>(address)(&a, &b)));
            }
        }
    }
    return bad;
}

const unsigned kEmptyRange4[] = {
    0x004b69c0, 0x005cd490, 0x006a4f90, 0x006a4fc0,
    0x00702230, 0x007022d0, 0x00702320, 0x00702470,
};

int EmptyRange4Case() {
    using Fn = bool NFS_THISCALL(const unsigned*);
    int bad = 0;
    for (unsigned address : kEmptyRange4) {
        unsigned storage[8] = {0};
        // Четыре состояния: не выделено; выделено и пусто; один элемент; три.
        for (unsigned state = 0; state < 4; ++state) {
            unsigned* const data = storage + 4;
            storage[0] = 0xdeadbeefu;
            storage[1] = state == 0 ? 0u : reinterpret_cast<unsigned>(data);
            storage[2] = state == 0   ? 0u
                         : state == 1 ? reinterpret_cast<unsigned>(data)
                         : state == 2 ? reinterpret_cast<unsigned>(data + 1)
                                      : reinterpret_cast<unsigned>(data + 3);
            char what[32];
            snprintf(what, sizeof what, "состояние %u", state);
            bad += SameWord(
                what, address,
                static_cast<unsigned>(nfs::stl::EmptyRange4(storage)),
                static_cast<unsigned>(nfs::OriginalAt<Fn>(address)(storage)));
        }
    }
    return bad;
}

// --- поиск по цепочке ------------------------------------------------------

const unsigned kFindInChain[] = {
    0x004567d0, 0x00456800, 0x0047b950, 0x00676630, 0x006f3d20, 0x00708f20,
};

int FindInChainCase() {
    using Fn = unsigned**(unsigned**, unsigned*, const unsigned*,
                          const unsigned*);
    int bad = 0;
    for (unsigned address : kFindInChain) {
        // Четыре узла и хвост: link на +0x00, слово на +0x08.
        unsigned nodes[5][3];
        for (unsigned i = 0; i < 5; ++i) {
            nodes[i][0] = i + 1 < 5 ? reinterpret_cast<unsigned>(nodes[i + 1])
                                    : 0u;
            nodes[i][1] = 0;
            nodes[i][2] = i * 10u;
        }
        unsigned* const last = nodes[4];

        // Есть, нет, первый, последний, пустой диапазон.
        static const unsigned kWanted[] = {0u, 10u, 30u, 40u, 99u};
        for (unsigned wanted : kWanted) {
            unsigned* oursSlot = nullptr;
            unsigned* theirsSlot = nullptr;
            char what[48];
            snprintf(what, sizeof what, "искали %u", wanted);

            unsigned** const oursBack =
                nfs::stl::FindInChain(&oursSlot, nodes[0], last, &wanted);
            unsigned** const theirsBack = nfs::OriginalAt<Fn>(address)(
                &theirsSlot, nodes[0], last, &wanted);
            bad += SamePointer(what, address, oursSlot, nodes, theirsSlot,
                               nodes);
            bad += SamePointer(what, address, oursBack, &oursSlot, theirsBack,
                               &theirsSlot);
        }

        unsigned wanted = 0;
        unsigned* oursSlot = nullptr;
        unsigned* theirsSlot = nullptr;
        nfs::stl::FindInChain(&oursSlot, last, last, &wanted);
        nfs::OriginalAt<Fn>(address)(&theirsSlot, last, last, &wanted);
        bad += SamePointer("пустая цепочка", address, oursSlot, nodes,
                           theirsSlot, nodes);
    }
    return bad;
}

// --- заполнение ------------------------------------------------------------

const unsigned kFillNPairs[] = {
    0x004c1470, 0x00504b20, 0x005d1620, 0x005d35f0, 0x005d3620, 0x00676700,
};

int FillNPairsCase() {
    using Fn = Pair*(Pair*, unsigned, const Pair*);
    int bad = 0;
    for (unsigned address : kFillNPairs) {
        for (unsigned count = 0; count <= 4; ++count) {
            Pair value;
            value.key = 0x5a5a5a5au;
            value.value = 0xa5a5a5a5u;
            Pair ours[8];
            Pair theirs[8];
            memset(ours, 0xcd, sizeof ours);
            memcpy(theirs, ours, sizeof theirs);

            char what[48];
            snprintf(what, sizeof what, "%u элементов", count);
            Pair* const oursBack = nfs::stl::FillNPairs(ours, count, &value);
            Pair* const theirsBack =
                nfs::OriginalAt<Fn>(address)(theirs, count, &value);
            bad += SameBytes(what, address, ours, theirs, sizeof ours);
            bad += SamePointer(what, address, oursBack, ours, theirsBack,
                               theirs);
        }

        // Нулевое назначение при нулевом счёте — тот самый случай, ради
        // которого ответ сравнивается на ноль, а не только на смещение.
        Pair value = {0, 0};
        Pair* const oursBack = nfs::stl::FillNPairs(nullptr, 0, &value);
        Pair* const theirsBack =
            nfs::OriginalAt<Fn>(address)(nullptr, 0, &value);
        bad += SamePointer("ноль в ноль", address, oursBack, nullptr,
                           theirsBack, nullptr);
    }
    return bad;
}

const unsigned kFillPairs[] = {
    0x004b7ba0, 0x005007e0, 0x005cd9a0, 0x005cda10, 0x005cda40, 0x00676490,
};

int FillPairsCase() {
    using Fn = Pair*(Pair*, Pair*, const Pair*);
    int bad = 0;
    for (unsigned address : kFillPairs) {
        for (unsigned count = 0; count <= 4; ++count) {
            Pair value;
            value.key = 0x5a5a5a5au;
            value.value = 0xa5a5a5a5u;
            Pair ours[8];
            Pair theirs[8];
            memset(ours, 0xcd, sizeof ours);
            memcpy(theirs, ours, sizeof theirs);

            char what[48];
            snprintf(what, sizeof what, "%u элементов", count);
            Pair* const oursBack =
                nfs::stl::FillPairs(ours, ours + count, &value);
            Pair* const theirsBack =
                nfs::OriginalAt<Fn>(address)(theirs, theirs + count, &value);
            bad += SameBytes(what, address, ours, theirs, sizeof ours);
            bad += SamePointer(what, address, oursBack, ours, theirsBack,
                               theirs);
        }
    }
    return bad;
}

const unsigned kCopyUnchecked[] = {
    0x004b7ea0, 0x004c0e90, 0x00500870, 0x00504a80, 0x005cdb10, 0x005d1470,
};

int CopyPairsUncheckedCase() {
    using Fn = Pair*(const Pair*, const Pair*, Pair*);
    int bad = 0;
    for (unsigned address : kCopyUnchecked) {
        for (unsigned count = 0; count <= 4; ++count) {
            Pair source[4];
            Pair ours[8];
            Pair theirs[8];
            FillPlain(source, 4, count);
            memset(ours, 0xcd, sizeof ours);
            memcpy(theirs, ours, sizeof theirs);

            char what[48];
            snprintf(what, sizeof what, "%u элементов", count);
            Pair* const oursBack =
                nfs::stl::CopyPairsUnchecked(source, source + count, ours);
            Pair* const theirsBack =
                nfs::OriginalAt<Fn>(address)(source, source + count, theirs);
            bad += SameBytes(what, address, ours, theirs, sizeof ours);
            bad += SamePointer(what, address, oursBack, ours, theirsBack,
                               theirs);
        }
    }
    return bad;
}

const unsigned kCopyBackward[] = {
    0x004b7f40, 0x005008a0, 0x005cdb70, 0x005cdba0, 0x005cdbd0,
    0x0066f460, 0x004c11c0, 0x00504ab0, 0x005d14a0, 0x005d1500,
};

int CopyBackwardPairsCase() {
    using Fn = Pair*(const Pair*, const Pair*, Pair*);
    int bad = 0;
    for (unsigned address : kCopyBackward) {
        for (unsigned count = 0; count <= 4; ++count) {
            Pair source[4];
            Pair ours[8];
            Pair theirs[8];
            FillPlain(source, 4, count);
            memset(ours, 0xcd, sizeof ours);
            memcpy(theirs, ours, sizeof theirs);

            char what[48];
            snprintf(what, sizeof what, "%u элементов", count);
            Pair* const oursBack = nfs::stl::CopyBackwardPairs(
                source, source + count, ours + 8);
            Pair* const theirsBack = nfs::OriginalAt<Fn>(address)(
                source, source + count, theirs + 8);
            bad += SameBytes(what, address, ours, theirs, sizeof ours);
            bad += SamePointer(what, address, oursBack, ours, theirsBack,
                               theirs);
        }

        // Дыра внутри самого себя — то, ради чего эта копия и существует:
        // источник и назначение перекрываются, назначение выше источника.
        Pair ours[8];
        Pair theirs[8];
        FillPlain(ours, 8, 3);
        memcpy(theirs, ours, sizeof theirs);
        nfs::stl::CopyBackwardPairs(ours + 1, ours + 5, ours + 7);
        nfs::OriginalAt<Fn>(address)(theirs + 1, theirs + 5, theirs + 7);
        bad += SameBytes("дыра внутри себя", address, ours, theirs,
                         sizeof ours);
    }
    return bad;
}

const unsigned kRemoveCopy[] = {
    0x00676680, 0x006f05a0, 0x006f0600, 0x006f0660,
};

int RemoveCopyPairsCase() {
    using Fn = Pair*(const Pair*, const Pair*, Pair*, const unsigned*);
    int bad = 0;
    for (unsigned address : kRemoveCopy) {
        for (unsigned seed = 0; seed < kWordCount; ++seed) {
            Pair source[6];
            for (unsigned i = 0; i < 6; ++i) {
                source[i].key = kWords[i % kWordCount];
                source[i].value = 0x22220000u + i;
            }
            Pair ours[8];
            Pair theirs[8];
            memset(ours, 0xcd, sizeof ours);
            memcpy(theirs, ours, sizeof theirs);

            const unsigned value = kWords[seed];
            char what[48];
            snprintf(what, sizeof what, "без %08x", value);
            Pair* const oursBack =
                nfs::stl::RemoveCopyPairs(source, source + 6, ours, &value);
            Pair* const theirsBack = nfs::OriginalAt<Fn>(address)(
                source, source + 6, theirs, &value);
            bad += SameBytes(what, address, ours, theirs, sizeof ours);
            bad += SamePointer(what, address, oursBack, ours, theirsBack,
                               theirs);
        }

        Pair source[1];
        FillPlain(source, 1, 0);
        const unsigned value = 0;
        Pair ours[2];
        Pair theirs[2];
        memset(ours, 0xcd, sizeof ours);
        memcpy(theirs, ours, sizeof theirs);
        Pair* const oursBack =
            nfs::stl::RemoveCopyPairs(source, source, ours, &value);
        Pair* const theirsBack =
            nfs::OriginalAt<Fn>(address)(source, source, theirs, &value);
        bad += SamePointer("пусто", address, oursBack, ours, theirsBack,
                           theirs);
    }
    return bad;
}

const unsigned kStoreIfNotNull[] = {
    0x005791e0, 0x00579220, 0x00579260, 0x005793c0, 0x005cd9e0, 0x00629db0,
    0x00657a30, 0x00657a60, 0x006ceae0, 0x007034f0, 0x0076bdb0,
};

int StoreIfNotNullCase() {
    using Fn = unsigned*(unsigned*, const unsigned*);
    int bad = 0;
    for (unsigned address : kStoreIfNotNull) {
        unsigned ours = 0xcdcdcdcdu;
        unsigned theirs = 0xcdcdcdcdu;
        const unsigned value = 0x33445566u;

        unsigned* const oursBack = nfs::stl::StoreIfNotNull(&ours, &value);
        unsigned* const theirsBack =
            nfs::OriginalAt<Fn>(address)(&theirs, &value);
        bad += SameWord("запись", address, ours, theirs);
        bad += SamePointer("запись", address, oursBack, &ours, theirsBack,
                           &theirs);

        unsigned* const oursNull = nfs::stl::StoreIfNotNull(nullptr, &value);
        unsigned* const theirsNull =
            nfs::OriginalAt<Fn>(address)(nullptr, &value);
        bad += SamePointer("в ноль", address, oursNull, nullptr, theirsNull,
                           nullptr);
    }
    return bad;
}

// --- заголовок блока -------------------------------------------------------

const unsigned kBlockOfMember[] = {
    0x005199e0, 0x00519ae0, 0x00528010, 0x00577860, 0x00577890,
    0x005778c0, 0x00577930, 0x005779d0, 0x00577c20, 0x00577c50,
    0x00577c80, 0x00577cc0, 0x007a7d80,
};

int BlockOfMemberCase() {
    using Fn = void* NFS_THISCALL(void* const*);
    int bad = 0;
    for (unsigned address : kBlockOfMember) {
        unsigned char storage[16] = {0};
        void* self[2];
        self[0] = nullptr;
        self[1] = storage + 8;
        void* const oursBack = nfs::stl::IconPanel_GetHead(self);
        void* const theirsBack = nfs::OriginalAt<Fn>(address)(self);
        bad += SamePointer("есть блок", address, oursBack, storage,
                           theirsBack, storage);

        self[1] = nullptr;
        void* const oursNull = nfs::stl::IconPanel_GetHead(self);
        void* const theirsNull = nfs::OriginalAt<Fn>(address)(self);
        bad += SamePointer("нет блока", address, oursNull, nullptr,
                           theirsNull, nullptr);
    }
    return bad;
}

const unsigned kBlockOfPointer[] = {
    0x00488280, 0x004ffa20, 0x00519910, 0x00519b30, 0x005778a0, 0x00577b20,
    0x00577c00, 0x00577c60, 0x00577c90, 0x00577cb0, 0x00577cf0, 0x0073f400,
    0x00769a30, 0x007a7b60, 0x007a7bf0, 0x007a7d60,
};

int BlockOfPointerCase() {
    using Fn = void* NFS_THISCALL(void*);
    int bad = 0;
    for (unsigned address : kBlockOfPointer) {
        unsigned char storage[16] = {0};
        void* const data = storage + 8;
        void* const oursBack = nfs::stl::BlockOfPointer(data);
        void* const theirsBack = nfs::OriginalAt<Fn>(address)(data);
        bad += SamePointer("есть блок", address, oursBack, storage,
                           theirsBack, storage);

        void* const oursNull = nfs::stl::BlockOfPointer(nullptr);
        void* const theirsNull = nfs::OriginalAt<Fn>(address)(nullptr);
        bad += SamePointer("нет блока", address, oursNull, nullptr,
                           theirsNull, nullptr);
    }
    return bad;
}

// --- изъятие ---------------------------------------------------------------

const unsigned kErasePair[] = {0x004cb560, 0x00509300, 0x005d5240};

int ErasePairCase() {
    using Fn = Pair** NFS_THISCALL(void*, Pair**, Pair*);
    int bad = 0;
    for (unsigned address : kErasePair) {
        for (unsigned at = 0; at < 5; ++at) {
            Pair oursData[5];
            Pair theirsData[5];
            FillPlain(oursData, 5, at);
            memcpy(theirsData, oursData, sizeof theirsData);

            // Вектор: данные на +0x04, конец на +0x08.
            void* oursVec[3] = {nullptr, oursData, oursData + 5};
            void* theirsVec[3] = {nullptr, theirsData, theirsData + 5};

            Pair* oursSlot = nullptr;
            Pair* theirsSlot = nullptr;
            char what[48];
            snprintf(what, sizeof what, "изъят %u", at);

            Pair** const oursBack =
                nfs::stl::ErasePair(oursVec, &oursSlot, oursData + at);
            Pair** const theirsBack = nfs::OriginalAt<Fn>(address)(
                theirsVec, &theirsSlot, theirsData + at);

            bad += SameBytes(what, address, oursData, theirsData,
                             sizeof oursData);
            bad += SamePointer(what, address, oursVec[2], oursData,
                               theirsVec[2], theirsData);
            bad += SamePointer(what, address, oursSlot, oursData, theirsSlot,
                               theirsData);
            bad += SamePointer(what, address, oursBack, &oursSlot, theirsBack,
                               &theirsSlot);
        }
    }
    return bad;
}

const unsigned kUnlink[] = {0x005aef40, 0x005b3bd0};

int UnlinkAndPoisonCase() {
    using Fn = void NFS_THISCALL(void*, unsigned*);
    int bad = 0;
    for (unsigned address : kUnlink) {
        // Три узла в списке: next на +0x04, prev на +0x08. Изымается каждый,
        // и отдельно — узел, которого в списке нет.
        for (unsigned at = 0; at < 4; ++at) {
            unsigned oursNodes[4][3];
            unsigned theirsNodes[4][3];
            unsigned oursList[4];
            unsigned theirsList[4];

            auto build = [](unsigned nodes[4][3], unsigned list[4]) {
                for (unsigned i = 0; i < 3; ++i) {
                    nodes[i][0] = 0x77770000u + i;
                    nodes[i][1] = i + 1 < 3
                                      ? reinterpret_cast<unsigned>(nodes[i + 1])
                                      : 0u;
                    nodes[i][2] =
                        i > 0 ? reinterpret_cast<unsigned>(nodes[i - 1]) : 0u;
                }
                // Четвёртый — вне списка.
                nodes[3][0] = 0x7777ffffu;
                nodes[3][1] = 0u;
                nodes[3][2] = 0u;

                list[0] = 0xdeadbeefu;
                list[1] = 3u;
                list[2] = reinterpret_cast<unsigned>(nodes[0]);
                list[3] = reinterpret_cast<unsigned>(nodes[2]);
            };
            build(oursNodes, oursList);
            build(theirsNodes, theirsList);

            char what[48];
            snprintf(what, sizeof what, "узел %u", at);

            nfs::stl::UnlinkAndPoison(oursList, oursNodes[at]);
            nfs::OriginalAt<Fn>(address)(theirsList, theirsNodes[at]);

            // Указатели у двух сторон свои: сравнивается счётчик, слова узлов
            // и то, на какие узлы показывают концы списка.
            bad += SameWord(what, address, oursList[1], theirsList[1]);
            for (unsigned i = 0; i < 4; ++i) {
                char slot[64];
                snprintf(slot, sizeof slot, "%s, слово узла %u", what, i);
                bad += SameWord(slot, address, oursNodes[i][0],
                                theirsNodes[i][0]);
                for (unsigned link = 1; link < 3; ++link) {
                    snprintf(slot, sizeof slot, "%s, связь %u узла %u", what,
                             link, i);
                    bad += SameLink(slot, address, oursNodes[i][link],
                                    oursNodes, theirsNodes[i][link],
                                    theirsNodes, sizeof oursNodes);
                }
            }
            for (unsigned end = 2; end < 4; ++end) {
                char slot[48];
                snprintf(slot, sizeof slot, "%s, конец %u", what, end);
                bad += SamePointer(slot, address,
                                   reinterpret_cast<void*>(oursList[end]),
                                   oursNodes,
                                   reinterpret_cast<void*>(theirsList[end]),
                                   theirsNodes);
            }
        }

        // Ноль вместо узла.
        unsigned oursList[4] = {0, 3, 0, 0};
        unsigned theirsList[4] = {0, 3, 0, 0};
        nfs::stl::UnlinkAndPoison(oursList, nullptr);
        nfs::OriginalAt<Fn>(address)(theirsList, nullptr);
        bad += SameBytes("ноль вместо узла", address, oursList, theirsList,
                         sizeof oursList);
    }
    return bad;
}

// --- поиск, отдающий ответ в eax -------------------------------------------

const unsigned kLowerDirect[] = {0x00456830, 0x005d3530};

int LowerBound8DirectCase() {
    using Fn = Pair*(Pair*, Pair*, const unsigned*);
    int bad = 0;
    for (unsigned address : kLowerDirect) {
        for (unsigned count = 0; count <= 6; ++count) {
            Pair table[6];
            FillSorted(table, count, count);
            for (unsigned key = 0; key <= 2 * count + 1; ++key) {
                char what[64];
                snprintf(what, sizeof what, "%u элементов, ключ %u", count,
                         key);
                Pair* const oursBack =
                    nfs::stl::LowerBound8Direct(table, table + count, &key);
                Pair* const theirsBack =
                    nfs::OriginalAt<Fn>(address)(table, table + count, &key);
                bad += SamePointer(what, address, oursBack, table, theirsBack,
                                   table);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004b8180, "stl::CopyPairs", CopyPairsCase);
NFS_DIFF_CASE(0x004c9990, "stl::LowerBound8", LowerBound8Case);
NFS_DIFF_CASE(0x004c9940, "stl::UpperBound8", UpperBound8Case);
NFS_DIFF_CASE(0x00453610, "stl::SwapPairs", SwapPairsCase);
NFS_DIFF_CASE(0x004e4d00, "stl::SwapWords", SwapWordsCase);
NFS_DIFF_CASE(0x00695e90, "stl::SwapBlocks", SwapBlocksCase);
NFS_DIFF_CASE(0x00453640, "stl::PushHeap8", PushHeap8Case);
NFS_DIFF_CASE(0x005e2440, "stl::PushHeap4", PushHeap4Case);
NFS_DIFF_CASE(0x004c1ad0, "stl::Median3Pairs", Median3Case);
NFS_DIFF_CASE(0x004ab080, "stl::LessFirstWord", LessFirstWordCase);
NFS_DIFF_CASE(0x00452e70, "stl::LessThroughPointers", LessThroughPointersCase);
NFS_DIFF_CASE(0x004b69c0, "stl::EmptyRange4", EmptyRange4Case);
NFS_DIFF_CASE(0x004567d0, "stl::FindInChain", FindInChainCase);
NFS_DIFF_CASE(0x004c1470, "stl::FillNPairs", FillNPairsCase);
NFS_DIFF_CASE(0x004b7ba0, "stl::FillPairs", FillPairsCase);
NFS_DIFF_CASE(0x004b7ea0, "stl::CopyPairsUnchecked", CopyPairsUncheckedCase);
NFS_DIFF_CASE(0x004b7f40, "stl::CopyBackwardPairs", CopyBackwardPairsCase);
NFS_DIFF_CASE(0x00676680, "stl::RemoveCopyPairs", RemoveCopyPairsCase);
NFS_DIFF_CASE(0x005791e0, "stl::StoreIfNotNull", StoreIfNotNullCase);
NFS_DIFF_CASE(0x005199e0, "stl::IconPanel_GetHead", BlockOfMemberCase);
NFS_DIFF_CASE(0x00488280, "stl::BlockOfPointer", BlockOfPointerCase);
NFS_DIFF_CASE(0x004cb560, "stl::ErasePair", ErasePairCase);
NFS_DIFF_CASE(0x005aef40, "stl::UnlinkAndPoison", UnlinkAndPoisonCase);
NFS_DIFF_CASE(0x00456830, "stl::LowerBound8Direct", LowerBound8DirectCase);
