#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/lua/state/value_stack.h"
#include "game/memory/byte_memory.h"
#include "game/string/string.h"
#include "game/thread/thread_launcher.h"

namespace {

// ------------------------------------------------------------ parseint

int ParseIntCase() {
    using Fn = int(const char*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083abc0);

    // Старший бит в символе — знаковый индекс читает ПЕРЕД таблицей;
    // длинная строка — накопление крутится по модулю 2^32.
    static const char kHigh[] = {'1', static_cast<char>(0x80), '2', 0};
    static const char* const kTexts[] = {
        nullptr, "", "0", "7", "123", "-45", "+7", "-", "+", "$",
        "$ff", "$FF", "$10", "-$5", "12a", "a12", " 1", "1 2",
        "0009", "2147483647", "2147483648", "-2147483648",
        "99999999999999999999", "-99999999999999999999",
        "$ffffffff", "$100000001", kHigh,
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kTexts) / sizeof(kTexts[0]); ++i) {
        const int ours = nfs::str::ParseInt(kTexts[i], 0x5a5a5a5a);
        const int theirs = original(kTexts[i], 0x5a5a5a5a);
        char what[64];
        snprintf(what, sizeof(what), "parse[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------------ memcpy

int CopyBytesCase() {
    using Fn = void*(void*, const void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x007c4840);

    // Пары (смещение src, смещение dst, длина) в общем буфере: вперёд,
    // назад, вплотную, сам в себя, ноль, невыровненно, за границу слова.
    static const unsigned kMoves[][3] = {
        {0, 40, 16},   // не пересекаются
        {0, 8, 24},    // dst внутри src — обратный путь
        {8, 0, 24},    // src впереди — прямой путь при пересечении
        {4, 4, 12},    // сам в себя
        {1, 34, 17},   // невыровненные края
        {0, 33, 3},    // короче слова
        {5, 62, 1},    // один байт
        {0, 32, 0},    // ноль байт
        {3, 11, 8},    // встык
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kMoves) / sizeof(kMoves[0]); ++i) {
        unsigned char ours_buf[64], theirs_buf[64];
        for (unsigned j = 0; j < 64; ++j) {
            ours_buf[j] = theirs_buf[j] = static_cast<unsigned char>(j * 7);
        }
        const unsigned s = kMoves[i][0], d = kMoves[i][1], n = kMoves[i][2];
        void* const ours_ret =
            nfs::memory::Copy(ours_buf + d, ours_buf + s, n);
        void* const theirs_ret = original(theirs_buf + d, theirs_buf + s, n);

        char what[64];
        snprintf(what, sizeof(what), "copy[%u]", i);
        bad += nfs::diff::CompareWords(what, ours_buf, theirs_buf, 64);
        const unsigned off_a =
            static_cast<unsigned>(static_cast<unsigned char*>(ours_ret) -
                                  ours_buf);
        const unsigned off_b =
            static_cast<unsigned>(static_cast<unsigned char*>(theirs_ret) -
                                  theirs_buf);
        bad += nfs::diff::CompareWords("copy возврат", &off_a, &off_b,
                                       sizeof(off_a));
    }
    return bad;
}

// ------------------------------------------------------------ конструктор

int Construct589300Case() {
    using nfs::frontend::FEToggleWidget;
    using Fn = FEToggleWidget* NFS_THISCALL(FEToggleWidget*, unsigned char);
    Fn* const original = nfs::OriginalAt<Fn>(0x00589300);
    struct Storage {
        FEToggleWidget widget;
        unsigned char tail[4];
    };
    static_assert(sizeof(Storage) == 0x60);

    static const unsigned char kFlags[] = {0u, 1u, 0x7fu, 0xffu};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kFlags); ++i) {
        // Узор до вызова: поля +0x04/+0x08 конструктор обязан НЕ трогать,
        // и узор это докажет.
        Storage ours{}, theirs{};
        auto* const ours_obj = reinterpret_cast<unsigned char*>(&ours);
        auto* const theirs_obj = reinterpret_cast<unsigned char*>(&theirs);
        for (unsigned j = 0; j < sizeof(Storage); ++j) {
            ours_obj[j] = theirs_obj[j] = static_cast<unsigned char>(0xa5 - j);
        }
        auto* const ours_ret = FEToggleWidget::InitializeStorage(&ours.widget, kFlags[i]);
        auto* const theirs_ret = original(&theirs.widget, kFlags[i]);

        char what[64];
        snprintf(what, sizeof(what), "ctor589300[%u]", i);
        bad += nfs::diff::CompareWords(what, ours_obj, theirs_obj,
                                       sizeof(Storage));
        const unsigned off_a = reinterpret_cast<unsigned>(ours_ret) -
                               reinterpret_cast<unsigned>(ours_obj);
        const unsigned off_b = reinterpret_cast<unsigned>(theirs_ret) -
                               reinterpret_cast<unsigned>(theirs_obj);
        bad += nfs::diff::CompareWords("ctor возврат", &off_a, &off_b,
                                       sizeof(off_a));
    }
    return bad;
}

// ------------------------------------------------------------ индексатор

int ResolveTagCase() {
    using namespace nfs::lua;
    using Fn = Value* __attribute__((regparm(2)))(ValueStack*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00605950);

    Value entries[16]{};
    alignas(Value) unsigned char closure[16 * sizeof(Value) + 8]{};
    closure[7] = 5;
    Value frame{0u, reinterpret_cast<unsigned>(closure)};
    SharedValues shared{};
    ValueStack state{};
    state.top = entries;
    state.base = &frame + 1;
    state.shared = &shared;

    static const int kIndexes[] = {
        0, 1, 2, 15, -1, -9999, -10000, -10001,
        -10002, -10003, -10006, -10007, -10100,
    };
    // -10002..-10006 — n = 1..5 внутри ёмкости; -10007 — n = 6 > 5 → ноль.

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kIndexes) / sizeof(kIndexes[0]); ++i) {
        Value* const ours = state.PseudoIndex(kIndexes[i]);
        Value* const theirs = original(&state, kIndexes[i]);
        // Both sides borrow the same state, closure and registry.
        char what[64];
        snprintf(what, sizeof(what), "resolve[%u] (%d)", i, kIndexes[i]);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------------ диспетчер

unsigned g_seen_argument;
int CellPayload(unsigned argument) {
    g_seen_argument = argument;
    return static_cast<int>(argument * 3u + 1u);
}

int DispatchCellCase() {
    using nfs::thread::ThreadLaunchPacket;
    using Fn = int NFS_STDCALL(ThreadLaunchPacket*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007ec1d3);

    int bad = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        ThreadLaunchPacket ours_cell{0xdeadbeefu, &CellPayload, 41u + pass};
        ThreadLaunchPacket theirs_cell{0xdeadbeefu, &CellPayload, 41u + pass};

        g_seen_argument = 0;
        const int ours = nfs::thread::ThreadLauncher::Dispatch(&ours_cell);
        const unsigned ours_seen = g_seen_argument;
        g_seen_argument = 0;
        const int theirs = original(&theirs_cell);
        const unsigned theirs_seen = g_seen_argument;

        bad += nfs::diff::CompareWords("cell ответ", &ours, &theirs,
                                       sizeof(ours));
        bad += nfs::diff::CompareWords("cell аргумент", &ours_seen,
                                       &theirs_seen, sizeof(ours_seen));
        bad += nfs::diff::CompareWords("cell память", &ours_cell, &theirs_cell,
                                       sizeof(ours_cell));
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0083abc0, "ParseInt", ParseIntCase);
NFS_DIFF_CASE(0x007c4840, "CopyBytes", CopyBytesCase);
NFS_DIFF_CASE(0x00589300, "Construct_589300", Construct589300Case);
NFS_DIFF_CASE(0x00605950, "ResolveTag", ResolveTagCase);
NFS_DIFF_CASE(0x007ec1d3, "DispatchCell", DispatchCellCase);
