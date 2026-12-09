#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/array/wordvector.h"

// Разборы девятой партии: векторок слов 0x41ae50 (Add), 0x41ae90 (Reserve)
// и политика роста 0x41af30. Вся политика векторка уходит в vtable, и стенд
// подсовывает свою: Allocate раздаёт из статической арены, Release и
// PreGrow только протоколируются, GrownCapacity повторяет формулу 0x41af30.
// Сравнивается всё наблюдаемое: поля векторка (data — смещением от арены),
// байты арены и полный протокол вызовов политики.
//
// Чего здесь нет и почему: соседних листьев списков (0x41ad70 и далее) —
// Drain_41ae00 уходит в gFastMem, чьё состояние в стенде общее для двух
// прогонов, а остальные тривиальны и покрываются abi/regs; мёртвой рекурсии
// внутри цикла копий Reserve — её не включить без политики, которая врёт
// о новой ёмкости, а стендовая не врёт.

namespace nfs::array {
using wordvecdetail::WordVec;
void NFS_THISCALL WordVecAdd(WordVec* self, const unsigned* value);
}  // namespace nfs::array

// The diff hook shim exports the real internal growth entry for this slot.
extern const void* const g_nfs_shim_0x0041af30;

namespace {

// ------------------------------------------------- стендовая политика

// Протокол: род вызова и оба аргумента, как их увидела политика.
enum { kAlloc = 1, kRelease = 2, kGrown = 3, kPreGrow = 4 };
struct Event {
    unsigned kind, a, b;
};
Event g_events[64];
unsigned g_event_count;

unsigned char g_arena[8192];
unsigned g_arena_used;
bool g_alloc_returns_same;  // сценарий «аллокатор вернул то же место»

void Log(unsigned kind, unsigned a, unsigned b) {
    if (g_event_count < 64) {
        g_events[g_event_count] = {kind, a, b};
    }
    ++g_event_count;
}

unsigned& FieldAt(void* self, unsigned offset) {
    return *reinterpret_cast<unsigned*>(static_cast<char*>(self) + offset);
}

void* NFS_THISCALL StandAllocate(void* self, unsigned wanted, unsigned align) {
    Log(kAlloc, wanted, align);
    if (g_alloc_returns_same) {
        return reinterpret_cast<void*>(FieldAt(self, 0x4));
    }
    void* const block = g_arena + g_arena_used;
    const unsigned words = wanted > 256u ? 256u : wanted;
    g_arena_used += words * 4u;
    return block;
}

void NFS_THISCALL StandRelease(void* self, void* old_data, unsigned old_cap) {
    (void)self;
    Log(kRelease,
        static_cast<unsigned>(static_cast<unsigned char*>(old_data) - g_arena),
        old_cap);
}

unsigned NFS_THISCALL StandGrown(void* self, unsigned wanted) {
    Log(kGrown, wanted, 0);
    const unsigned cap = FieldAt(self, 0x8);
    const unsigned grown = cap + (cap + 1u) / 2u;
    return wanted > grown ? wanted : grown;
}

void NFS_THISCALL StandPreGrow(void* self, unsigned wanted) {
    (void)self;
    Log(kPreGrow, wanted, 0);
}

void* g_vtbl[6] = {
    nullptr,
    reinterpret_cast<void*>(&StandAllocate),
    reinterpret_cast<void*>(&StandRelease),
    reinterpret_cast<void*>(&StandGrown),
    nullptr,
    reinterpret_cast<void*>(&StandPreGrow),
};

// Векторок как четыре сырых слова: vtable, data, capacity, count.
struct RawVec {
    unsigned words[4];
};

// Начальное состояние сценария: сколько слов уже лежит (кладутся значения
// 0x1000+i от начала арены), ёмкость, счётчик, и есть ли массив вообще.
struct Scenario {
    const char* name;
    int count;           // знаковый, как в объекте
    unsigned capacity;
    bool has_data;       // false -> data = null
    bool alloc_same;     // аллокатор вернёт тот же блок
    unsigned argument;   // Add: слово; Reserve: wanted
};

struct Snapshot {
    unsigned data_off, capacity, count;
    unsigned event_count;
    Event events[64];
    unsigned char arena[8192];
};

void Prepare(RawVec* vec, const Scenario& s) {
    memset(g_arena, 0xee, sizeof(g_arena));
    g_arena_used = 0;
    g_event_count = 0;
    memset(g_events, 0, sizeof(g_events));
    g_alloc_returns_same = s.alloc_same;

    vec->words[0] = reinterpret_cast<unsigned>(g_vtbl);
    if (s.has_data) {
        vec->words[1] = reinterpret_cast<unsigned>(g_arena);
        g_arena_used = s.capacity * 4u;
        for (int i = 0; i < s.count && i < 2048; ++i) {
            reinterpret_cast<unsigned*>(g_arena)[i] = 0x1000u + i;
        }
    } else {
        vec->words[1] = 0;
    }
    vec->words[2] = s.capacity;
    vec->words[3] = static_cast<unsigned>(s.count);
}

void Take(const RawVec* vec, Snapshot* out) {
    out->data_off = vec->words[1] == 0
                        ? 0xdeadbeefu
                        : vec->words[1] - reinterpret_cast<unsigned>(g_arena);
    out->capacity = vec->words[2];
    out->count = vec->words[3];
    out->event_count = g_event_count;
    memcpy(out->events, g_events, sizeof(g_events));
    memcpy(out->arena, g_arena, sizeof(g_arena));
}

int CompareRuns(const char* what, const Snapshot& ours, const Snapshot& theirs) {
    int bad = 0;
    char label[96];
    snprintf(label, sizeof(label), "%s поля", what);
    bad += nfs::diff::CompareWords(label, &ours.data_off, &theirs.data_off,
                                   3 * sizeof(unsigned));
    snprintf(label, sizeof(label), "%s протокол", what);
    bad += nfs::diff::CompareWords(label, &ours.event_count,
                                   &theirs.event_count, sizeof(unsigned));
    bad += nfs::diff::CompareWords(label, ours.events, theirs.events,
                                   sizeof(ours.events));
    snprintf(label, sizeof(label), "%s арена", what);
    bad += nfs::diff::CompareWords(label, ours.arena, theirs.arena,
                                   sizeof(ours.arena));
    return bad;
}

// ------------------------------------------------------------ Add

int AddCase() {
    using Fn = void NFS_THISCALL(void*, const unsigned*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0041ae50);

    static const Scenario kAdds[] = {
        {"add: есть место", 2, 8, true, false, 0xabcd0001u},
        {"add: впритык", 3, 3, true, false, 0xabcd0002u},
        {"add: пустой векторок", 0, 0, false, false, 0xabcd0003u},
        {"add: data=0, cap>0", 0, 5, false, false, 0xabcd0004u},
        {"add: count<0", -2, 5, true, false, 0xabcd0005u},
        {"add: тот же блок", 4, 4, true, true, 0xabcd0006u},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kAdds) / sizeof(kAdds[0]); ++i) {
        RawVec vec;
        Snapshot ours, theirs;
        Prepare(&vec, kAdds[i]);
        nfs::array::WordVecAdd(
            reinterpret_cast<nfs::array::WordVec*>(&vec), &kAdds[i].argument);
        Take(&vec, &ours);
        Prepare(&vec, kAdds[i]);
        original(&vec, &kAdds[i].argument);
        Take(&vec, &theirs);
        bad += CompareRuns(kAdds[i].name, ours, theirs);
    }
    // The original's LEA can wrap to a null slot without dereferencing either
    // data or value. Its following INC still advances the count modulo 2^32.
    const unsigned counts[] = {0u, 1u, 0x7fffffffu, 0x80000000u, 0xffffffffu};
    for (unsigned count : counts) {
        const auto prepareNullSlot = [&](RawVec& vec) {
            g_event_count = 0;
            memset(g_events, 0, sizeof(g_events));
            vec.words[0] = reinterpret_cast<unsigned>(g_vtbl);
            vec.words[1] = 0u - count * 4u;
            vec.words[2] = 0xffffffffu;
            vec.words[3] = count;
        };
        RawVec ours, theirs;
        prepareNullSlot(ours);
        nfs::array::WordVecAdd(
            reinterpret_cast<nfs::array::WordVec*>(&ours), nullptr);
        const unsigned oursEvents = g_event_count;
        prepareNullSlot(theirs);
        original(&theirs, nullptr);
        char label[64];
        snprintf(label, sizeof label, "add null-slot count %08x", count);
        bad += nfs::diff::CompareWords(label, ours.words, theirs.words,
                                       sizeof ours.words);
        bad += nfs::diff::CompareWords("null-slot policy calls", &oursEvents,
                                       &g_event_count, sizeof oursEvents);
        const unsigned expectedCount = count + 1u;
        bad += nfs::diff::CompareWords("null-slot count wrap", &ours.words[3],
                                       &expectedCount, sizeof expectedCount);
    }
    return bad;
}

// ------------------------------------------------------------ Reserve

int ReserveCase() {
    using Fn = void NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0041ae90);

    static const Scenario kReserves[] = {
        {"rsv: wanted<cap", 2, 8, true, false, 4u},
        {"rsv: wanted==cap", 2, 8, true, false, 8u},
        {"rsv: рост с копией", 3, 3, true, false, 7u},
        {"rsv: рост без старого", 0, 0, false, false, 6u},
        {"rsv: old_count==0", 0, 4, true, false, 9u},
        {"rsv: old_count<0", -3, 2, true, false, 5u},
        {"rsv: тот же блок", 3, 3, true, true, 10u},
        {"rsv: wanted огромный", 2, 2, true, false, 0xffffffffu},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kReserves) / sizeof(kReserves[0]); ++i) {
        RawVec vec;
        Snapshot ours, theirs;
        Prepare(&vec, kReserves[i]);
        nfs::array::WordVecReserve(
            reinterpret_cast<nfs::array::WordVec*>(&vec),
            kReserves[i].argument);
        Take(&vec, &ours);
        Prepare(&vec, kReserves[i]);
        original(&vec, kReserves[i].argument);
        Take(&vec, &theirs);
        bad += CompareRuns(kReserves[i].name, ours, theirs);
    }
    return bad;
}

// ------------------------------------------------------------ политика

int GrowByHalfCase() {
    using nfs::array::WordVec;
    using Fn = unsigned NFS_THISCALL(WordVec*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0041af30);
    Fn* const growth = reinterpret_cast<Fn*>(const_cast<void*>(g_nfs_shim_0x0041af30));

    static const unsigned kPairs[][2] = {
        {0, 0},          {0, 1},         {5, 1},          {5, 8},
        {5, 9},          {6, 9},         {1, 1},          {2, 4},
        {0xfffffffeu, 3}, {0xffffffffu, 3}, {0xaaaaaaaau, 0xffffffffu},
        {3, 0xffffffffu},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kPairs) / sizeof(kPairs[0]); ++i) {
        RawVec vec;
        vec.words[0] = reinterpret_cast<unsigned>(g_vtbl);
        vec.words[1] = 0;
        vec.words[2] = kPairs[i][0];  // capacity — единственное, что читается
        vec.words[3] = 0;
        auto* const words = reinterpret_cast<WordVec*>(&vec);
        const unsigned ours = growth(words, kPairs[i][1]);
        const unsigned theirs = original(words, kPairs[i][1]);
        char what[64];
        snprintf(what, sizeof(what), "grow[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0041ae50, "WordVecAdd", AddCase);
NFS_DIFF_CASE(0x0041ae90, "WordVecReserve", ReserveCase);
NFS_DIFF_CASE(0x0041af30, "GrowByHalfPolicy", GrowByHalfCase);
