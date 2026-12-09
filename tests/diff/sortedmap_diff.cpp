#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для src/game/stl/algorithms/sortedmap.cpp.
//
// Обе функции мутируют только переданный контейнер и никуда за пределы образа
// не уходят: 0x005d3480 и её помощник 0x005d1590 лежат внутри. Контейнер —
// три слова {что-то, begin, end}, пары держатся отсортированными по ключу.
//
// SortedInsert8 (0x005d7930) сюда НЕ входит: её 0x005d66e0 при нехватке
// ёмкости уходит в аллокатор игры, которого в стенде нет. FindByMatcher
// (0x005b8550) тоже: он обходит живой реестр с виртуальными вызовами.
//
// У SortedRemoveValue8 случай «значения нет» не подаётся сознательно:
// оригинал в нём уходит по памяти вверх до падения, и наша копия — тоже
// (см. комментарий в sortedmap.cpp). Вызывающие гарантируют наличие.

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
void* NFS_THISCALL SortedRemoveValue8(void* self, const void* value);
}  // namespace nfs::stl

namespace {

struct Pair {
    unsigned key;
    unsigned value;
};

struct Container {
    unsigned head;  // не трогается ни той, ни другой стороной
    Pair* begin;
    Pair* end;
};

// Наполнить контейнер копией образца.
void Fill(Container* c, Pair* storage, const Pair* sample, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        storage[i] = sample[i];
    }
    c->head = 0xdededede;
    c->begin = storage;
    c->end = storage + count;
}

int FindCase() {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005d59f0);

    static const Pair kSample[] = {
        {2u, 0x100u}, {4u, 0x200u}, {4u, 0x300u}, {9u, 0x400u},
        {0x80000001u, 0x500u},
    };
    const unsigned kCount = 5;
    // Ключи: первый, дубль (берётся первый из равных), последний, отсутствующие
    // по краям и в середине, и ключ со старшим битом — сравнение беззнаковое.
    static const unsigned kKeys[] = {2u, 4u, 9u, 0x80000001u,
                                     0u,  3u, 7u, 0xffffffffu};

    int bad = 0;
    for (unsigned k = 0; k < sizeof(kKeys) / sizeof(kKeys[0]); ++k) {
        Pair ours_data[8];
        Pair theirs_data[8];
        Container ours;
        Container theirs;
        Fill(&ours, ours_data, kSample, kCount);
        Fill(&theirs, theirs_data, kSample, kCount);

        void* const a = nfs::stl::SortedFindValue8(&ours, kKeys[k]);
        void* const b = original(&theirs, kKeys[k]);
        char what[64];
        snprintf(what, sizeof(what), "find key=%u ответ", kKeys[k]);
        bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
        // Сравнивается только заполненное: хвост буфера — мусор стека,
        // и стороны законно расходятся в нём.
        bad += nfs::diff::CompareWords("find контейнер", ours_data, theirs_data,
                                       sizeof(Pair) * kCount);
    }
    return bad;
}

int RemoveCase() {
    using Fn = void* NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005d5a50);

    static const Pair kSample[] = {
        {1u, 0xaaaau}, {3u, 0xbbbbu}, {3u, 0xaaaau}, {7u, 0xccccu},
    };
    // Удаление первого, среднего, последнего, дубля значения (уходит первый
    // по порядку) — и отдельно единственного элемента.
    static const unsigned kVictims[] = {0xaaaau, 0xbbbbu, 0xccccu};

    int bad = 0;
    for (unsigned k = 0; k < sizeof(kVictims) / sizeof(kVictims[0]); ++k) {
        Pair ours_data[8];
        Pair theirs_data[8];
        Container ours;
        Container theirs;
        Fill(&ours, ours_data, kSample, 4);
        Fill(&theirs, theirs_data, kSample, 4);

        void* const a = nfs::stl::SortedRemoveValue8(
            &ours, reinterpret_cast<void*>(kVictims[k]));
        void* const b = original(&theirs,
                                 reinterpret_cast<void*>(kVictims[k]));
        char what[64];
        snprintf(what, sizeof(what), "remove value=0x%x ответ смещением",
                 kVictims[k]);
        // Сами указатели у сторон законно разные: сравниваются смещения.
        const unsigned off_a =
            static_cast<unsigned>(static_cast<Pair*>(a) - ours_data);
        const unsigned off_b =
            static_cast<unsigned>(static_cast<Pair*>(b) - theirs_data);
        bad += nfs::diff::CompareWords(what, &off_a, &off_b, sizeof(off_a));
        const unsigned end_a =
            static_cast<unsigned>(ours.end - ours_data);
        const unsigned end_b =
            static_cast<unsigned>(theirs.end - theirs_data);
        bad += nfs::diff::CompareWords("remove end смещением", &end_a, &end_b,
                                       sizeof(end_a));
        bad += nfs::diff::CompareWords("remove контейнер", ours_data,
                                       theirs_data, sizeof(Pair) * 3);
    }

    // Единственный элемент.
    {
        Pair one[1];
        Pair theirs_one[1];
        Container ours;
        Container theirs;
        static const Pair kOne[] = {{5u, 0x1234u}};
        Fill(&ours, one, kOne, 1);
        Fill(&theirs, theirs_one, kOne, 1);
        nfs::stl::SortedRemoveValue8(&ours, reinterpret_cast<void*>(0x1234u));
        original(&theirs, reinterpret_cast<void*>(0x1234u));
        const unsigned end_a = static_cast<unsigned>(ours.end - one);
        const unsigned end_b = static_cast<unsigned>(theirs.end - theirs_one);
        bad += nfs::diff::CompareWords("remove единственный end", &end_a,
                                       &end_b, sizeof(end_a));
    }
    return bad;
}

NFS_DIFF_CASE(0x005d59f0, "SortedFindValue8", FindCase);
NFS_DIFF_CASE(0x005d5a50, "SortedRemoveValue8", RemoveCase);

}  // namespace
