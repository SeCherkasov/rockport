#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор восьми листьев из `src/game/audio/legacy/clearrecord.cpp`.
//
// Семь из восьми работают только с тем, на что им указали, и потому
// сравниваются на буферах стенда. Восьмой -- 0x0041AD00 -- смотрит в
// глобаль 0x0090D8E4, и она у обеих сторон одна: значение подставляется,
// снимается ответ, значение возвращается на место.
//
// Ответ у трёх из восьми -- сам объект, и сравнивать указатели напрямую
// нельзя: буферы у сторон свои. Сравнивается смещение от базы своего буфера,
// а «ничего» отделено от «начало буфера» часовым.
//
// Отдельно проверяется то, чего не видно в исходнике: 0x004C04E0 отвечает
// нулём, а не объектом, и один из трёх её вызывающих этот ноль проводит
// наружу. Ответ поэтому в наборе есть.

namespace nfs::ai {
void* NFS_THISCALL FirstListOwner_410d40(void*);
}  // namespace nfs::ai

namespace nfs::audio {
void* NFS_THISCALL FindNodeByKey_4d96b0(void*, void*);
void* NFS_THISCALL ConstructTaggedRecord_6539a0(void*);
void* NFS_THISCALL ClearRecord_4c04e0(void*);
}  // namespace nfs::audio

namespace nfs::frontend {
bool GPS_IsEngaged();
}  // namespace nfs::frontend

namespace nfs::memory {
unsigned CheckFlipMemoryByAddress(const void*, const void*);
}  // namespace nfs::memory

namespace nfs::world {
unsigned* bSetRandomSeed(unsigned, unsigned*);
}  // namespace nfs::world

// 0x00463D40 читается в src/game/memory/allocation/heapdebug.cpp -- это одно и то же
// тело, и второе его прочтение убрано отсюда, а не продублировано.
namespace nfs::memory {
void* NFS_THISCALL Construct_463d40(void*);
}  // namespace nfs::memory

namespace {

// Смещение ответа от базы своего буфера; -1 значит «ответа нет».
int OffsetIn(const void* answer, const unsigned char* base) {
    if (answer == nullptr) { return -1; }
    return static_cast<int>(static_cast<const unsigned char*>(answer) - base);
}

// --------------------------------------------------------------------------
// 0x00410D40 -- владелец первого узла списка, чья голова лежит по +0x44.
// Голова -- такой же узел, поэтому пустой список -- это узел, указывающий на
// саму голову; второй сторож, на ноль, у правильного списка не срабатывает
// никогда, и набор его всё равно проходит.

int CompareFirstListOwner(const char* what) {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x00410d40u);
    int mismatches = 0;

    unsigned char ourObject[0x80];
    unsigned char theirObject[0x80];

    // Три состояния: список пуст (голова на себя), голова обнулена, и в
    // списке есть узел.
    for (unsigned state = 0; state < 3; ++state) {
        memset(ourObject, 0x5a, sizeof ourObject);
        memset(theirObject, 0x5a, sizeof theirObject);

        unsigned char* const ourHead = ourObject + 0x44;
        unsigned char* const theirHead = theirObject + 0x44;
        if (state == 0) {
            *reinterpret_cast<void**>(ourHead) = ourHead;
            *reinterpret_cast<void**>(theirHead) = theirHead;
        } else if (state == 1) {
            *reinterpret_cast<void**>(ourHead) = nullptr;
            *reinterpret_cast<void**>(theirHead) = nullptr;
        } else {
            *reinterpret_cast<void**>(ourHead) = ourObject + 0x60;
            *reinterpret_cast<void**>(theirHead) = theirObject + 0x60;
        }

        const int ours =
            OffsetIn(nfs::ai::FirstListOwner_410d40(ourObject),
                     ourObject);
        const int them = OffsetIn(theirs(theirObject), theirObject);
        mismatches += nfs::diff::CompareWords(what, &ours, &them, sizeof ours);
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x004D96B0 -- узел цепочки, чьё слово по +0x1C равно ключу. Набор гоняет
// пустую цепочку, попадание в первый, в средний и в последний узел, и
// промах.

int CompareFindNodeByKey(const char* what) {
    using Fn = void* NFS_THISCALL(void*, void*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x004d96b0u);
    int mismatches = 0;

    const unsigned kNodes = 4;
    const unsigned kStride = 0x30;
    unsigned char ourArena[0x40 + kNodes * kStride];
    unsigned char theirArena[0x40 + kNodes * kStride];

    for (unsigned empty = 0; empty < 2; ++empty) {
        memset(ourArena, 0x5a, sizeof ourArena);
        memset(theirArena, 0x5a, sizeof theirArena);

        unsigned char* const arenas[2] = {ourArena, theirArena};
        for (unsigned side = 0; side < 2; ++side) {
            unsigned char* const arena = arenas[side];
            unsigned char* const first = arena + 0x40;
            *reinterpret_cast<void**>(arena + 0x10) =
                empty != 0 ? nullptr : static_cast<void*>(first);
            for (unsigned n = 0; n < kNodes; ++n) {
                unsigned char* const node = first + n * kStride;
                *reinterpret_cast<unsigned*>(node + 0x1c) = 0x1000u + n;
                *reinterpret_cast<void**>(node + 0x04) =
                    n + 1 < kNodes ? static_cast<void*>(node + kStride)
                                   : nullptr;
            }
        }

        const unsigned keys[] = {0x1000u, 0x1002u, 0x1003u, 0x2000u, 0u};
        for (unsigned k = 0; k < sizeof keys / sizeof keys[0]; ++k) {
            void* const key = reinterpret_cast<void*>(keys[k]);
            const int ours = OffsetIn(
                nfs::audio::FindNodeByKey_4d96b0(ourArena, key), ourArena);
            const int them =
                OffsetIn(theirs(theirArena, key), theirArena);
            mismatches +=
                nfs::diff::CompareWords(what, &ours, &them, sizeof ours);
        }
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// Три построителя разом: сравнивается и весь буфер, и ответ. Буфер берётся
// заведомо шире записи, чтобы промах за её конец был виден.

int CompareBuilder(const char* what, void* NFS_THISCALL (*ours)(void*),
                   unsigned address) {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const theirs = reinterpret_cast<Fn*>(address);
    int mismatches = 0;

    unsigned char ourObject[0x60];
    unsigned char theirObject[0x60];
    for (unsigned fill = 0; fill < 2; ++fill) {
        const unsigned char pattern = fill == 0 ? 0x00 : 0xcd;
        memset(ourObject, pattern, sizeof ourObject);
        memset(theirObject, pattern, sizeof theirObject);

        const int ourAnswer = OffsetIn(ours(ourObject), ourObject);
        const int theirAnswer = OffsetIn(theirs(theirObject), theirObject);
        mismatches += nfs::diff::CompareWords(what, ourObject, theirObject,
                                              sizeof ourObject);
        mismatches += nfs::diff::CompareWords(what, &ourAnswer, &theirAnswer,
                                              sizeof ourAnswer);
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x0041AD00 -- держит ли объект за глобалью что-нибудь по +0x74. Ответ
// байтовый, поэтому и снимается байтом: старшие биты `eax` оригинал не
// чистит, и требовать их совпадения значило бы требовать совпадения мусора.

int CompareAnythingHeld(const char* what) {
    using Fn = unsigned char();
    Fn* const theirs = reinterpret_cast<Fn*>(0x0041ad00u);
    int mismatches = 0;

    void** const global = reinterpret_cast<void**>(0x0090d8e4u);
    void* const saved = *global;

    unsigned char owner[0x80];
    const unsigned held[] = {0u, 1u, 0xffffffffu};

    for (unsigned state = 0; state < 4; ++state) {
        if (state == 0) {
            *global = nullptr;
        } else {
            memset(owner, 0x5a, sizeof owner);
            *reinterpret_cast<unsigned*>(owner + 0x74) = held[state - 1];
            *global = owner;
        }
        const unsigned char ours =
            nfs::frontend::GPS_IsEngaged() ? 1u : 0u;
        const unsigned char them = theirs() != 0 ? 1u : 0u;
        mismatches += nfs::diff::CompareWords(what, &ours, &them, sizeof ours);
    }

    *global = saved;
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x00460930 -- начинается ли блок второго указателя не ниже блока первого.
// Начало блока -- сам указатель минус полуслово по +0xA. Набор берёт равные
// начала, оба порядка и полуслово во всю ширину.

int CompareBlockOrder(const char* what) {
    using Fn = unsigned(const void*, const void*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x00460930u);
    int mismatches = 0;

    unsigned char arena[0x200];
    memset(arena, 0, sizeof arena);

    const unsigned offsets[] = {0x20u, 0x40u, 0x80u};
    const unsigned short backs[] = {0u, 4u, 0x20u, 0xffffu};

    for (unsigned a = 0; a < sizeof offsets / sizeof offsets[0]; ++a) {
        for (unsigned b = 0; b < sizeof offsets / sizeof offsets[0]; ++b) {
            for (unsigned p = 0; p < sizeof backs / sizeof backs[0]; ++p) {
                for (unsigned q = 0; q < sizeof backs / sizeof backs[0]; ++q) {
                    unsigned char* const first = arena + offsets[a];
                    unsigned char* const second = arena + offsets[b];
                    *reinterpret_cast<unsigned short*>(first + 0x0a) = backs[p];
                    *reinterpret_cast<unsigned short*>(second + 0x0a) =
                        backs[q];
                    const unsigned ours =
                        nfs::memory::CheckFlipMemoryByAddress(first,
                                                                      second);
                    const unsigned them = theirs(first, second);
                    mismatches +=
                        nfs::diff::CompareWords(what, &ours, &them,
                                                sizeof ours);
                }
            }
        }
    }
    return mismatches;
}

// --------------------------------------------------------------------------
// 0x00462890 -- рассеивание ключа в слово, на которое указали. Ответ --
// сам указатель, и он у сторон свой, поэтому сверяется записанное слово.

int CompareScatterKey(const char* what) {
    using Fn = unsigned*(unsigned, unsigned*);
    Fn* const theirs = reinterpret_cast<Fn*>(0x00462890u);
    int mismatches = 0;

    const unsigned keys[] = {0u,          1u,          0xffffffffu,
                             0x80000000u, 0x1d872b41u, 0x0badf00du,
                             0x7fffffffu, 0x12345678u};
    for (unsigned k = 0; k < sizeof keys / sizeof keys[0]; ++k) {
        unsigned ourWord = 0xa5a5a5a5u;
        unsigned theirWord = 0xa5a5a5a5u;
        unsigned* const ourAnswer =
            nfs::world::bSetRandomSeed(keys[k], &ourWord);
        unsigned* const theirAnswer = theirs(keys[k], &theirWord);
        mismatches +=
            nfs::diff::CompareWords(what, &ourWord, &theirWord, sizeof ourWord);
        const int ourSame = ourAnswer == &ourWord ? 1 : 0;
        const int theirSame = theirAnswer == &theirWord ? 1 : 0;
        mismatches +=
            nfs::diff::CompareWords(what, &ourSame, &theirSame, sizeof ourSame);
    }
    return mismatches;
}

int ObjectLeavesCase() {
    int mismatches = 0;
    mismatches += CompareFirstListOwner("FirstListOwner_410d40");
    mismatches += CompareFindNodeByKey("FindNodeByKey_4d96b0");
    mismatches += CompareBuilder("ConstructTaggedRecord_6539a0",
                                 nfs::audio::ConstructTaggedRecord_6539a0,
                                 0x006539a0u);
    mismatches += CompareBuilder("Construct_463d40",
                                 nfs::memory::Construct_463d40, 0x00463d40u);
    mismatches += CompareBuilder("ClearRecord_4c04e0",
                                 nfs::audio::ClearRecord_4c04e0,
                                 0x004c04e0u);
    mismatches += CompareAnythingHeld("GPS_IsEngaged");
    mismatches += CompareBlockOrder("CheckFlipMemoryByAddress");
    mismatches += CompareScatterKey("bSetRandomSeed");
    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x00410d40, "ObjectLeaves_410d40", ObjectLeavesCase);
