#include "game/frontend/widgets/array_scroller.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/career/career_counter_rows.h"
#include "game/frontend/career/career_counters.h"

#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Construct_5881c0(void*, void*, void*);
namespace {
template<class T> volatile T& Borrow(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
volatile unsigned& Word(void* base, unsigned offset) {
    typedef unsigned Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(reinterpret_cast<unsigned>(base) + offset);
}

struct RebuildState {
    CareerCounterRows* screen;
    int count;
    int worth;
    void* volatile pending;
    volatile bool pendingArmed;
};

void ReleasePendingRow(void* payload) {
    auto& state = *static_cast<RebuildState*>(payload);
    if (state.pendingArmed) {
        state.pendingArmed = false;
        ::nfs::memory::runtime::Release(state.pending);
    }
}

template<unsigned which, unsigned key>
__attribute__((always_inline)) inline void AppendRow(
        RebuildState& state, ArrayScroller* list, CareerCounters* counters) {
    counters->Read(which, &state.count, &state.worth);
    void* const node = ::nfs::memory::runtime::Allocate(0x24);
    state.pending = node;
    state.pendingArmed = true;
    if (node != nullptr) {
        unsigned count;
        unsigned worth;
        // The native rows snapshot both outputs before the constructor.
        if constexpr (which == 9 || which == 5 || which == 6) {
            count = static_cast<unsigned>(Borrow(state.count));
            worth = static_cast<unsigned>(Borrow(state.worth));
        } else {
            worth = static_cast<unsigned>(Borrow(state.worth));
            count = static_cast<unsigned>(Borrow(state.count));
        }
        Construct_5881c0(node, nullptr, nullptr);
        // The last three rows publish their fields in different orders.
        if constexpr (which == 5 || which == 6) Word(node, 0x20) = worth;
        if constexpr (which == 0) Word(node, 0x18) = count;
        Word(node, 0) = NFS_AT(rdata_0089C2D4, 0x10);
        if constexpr (which != 0) Word(node, 0x18) = count;
        Word(node, 0x1c) = key;
        if constexpr (which != 5 && which != 6) Word(node, 0x20) = worth;
    }
    // Each native state 0..8 returns to -1 before LinkThenAttach.
    state.pendingArmed = false;
    list->AppendDatum(node);
}

void RebuildRows(void* payload) {
    auto& state = *static_cast<RebuildState*>(payload);
    auto* const list = reinterpret_cast<ArrayScroller*>(reinterpret_cast<unsigned>(state.screen) + 0x2c);
    list->ClearData();
    void* const profiles = reinterpret_cast<void*>(
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CF90)));
    Borrow(state.count) = 0;
    Borrow(state.worth) = 0;
    void* const career = reinterpret_cast<void*>(Word(profiles, 0x10));
    auto* const counters = reinterpret_cast<CareerCounters*>(
        reinterpret_cast<unsigned>(career) + 0x90e0);

    AppendRow<9, 0x3682a8cf>(state, list, counters);
    AppendRow<8, 0x6de4810a>(state, list, counters);
    AppendRow<2, 0x89a9c941>(state, list, counters);
    AppendRow<1, 0x443b615f>(state, list, counters);
    AppendRow<4, 0xd3aa88da>(state, list, counters);
    AppendRow<3, 0xbdb16fea>(state, list, counters);
    AppendRow<5, 0xd320c6c3>(state, list, counters);
    AppendRow<6, 0xa83862af>(state, list, counters);
    AppendRow<0, 0x80e9ccb2>(state, list, counters);

    void* const table = reinterpret_cast<void*>(Word(list, 0));
    using Finalize = void NFS_THISCALL(void*);
    reinterpret_cast<Finalize*>(Word(table, 8))(list);
}
}  // namespace

void NFS_THISCALL CareerCounterRows::Rebuild() {
    RebuildState state;
    state.screen = this;
    state.pendingArmed = false;
    platform::RunWithRuntimeCleanup(RebuildRows, ReleasePendingRow, &state);
}

__attribute__((naked, noinline)) void NFS_THISCALL RebuildCareerCounterRowsEntry(
        CareerCounterRows*) {
#if defined(_WIN32)
    asm volatile("jmp __ZN3nfs8frontend17CareerCounterRows7RebuildEv");
#else
    asm volatile("jmp _ZN3nfs8frontend17CareerCounterRows7RebuildEv");
#endif
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051e6e0, nfs::frontend::RebuildCareerCounterRowsEntry);
NFS_DIAGNOSTIC_CODE(0x0051e6e0, nfs::frontend::RebuildCareerCounterRowsEntry);
