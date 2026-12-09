#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/memory/runtime_memory.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/frontend/screens/postracepursuitscreen.h"

#include <bit>
#include "core/hook.h"
#include "core/opaque.h"
#include "game/race/infractions/infraction_tracker.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"


namespace nfs::frontend {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
unsigned Bits(const volatile float& value) {
    return *reinterpret_cast<const volatile Word*>(&value);
}
unsigned UnsignedCountBits(unsigned count) {
    unsigned bits;
    // Native 5A2877..5A2884: retain signed FILD plus the conditional 2^32
    // correction and the single float32 spill, including its rounding point.
    const auto* correction = reinterpret_cast<const float*>(NFS_AT(sharedUnsigned32WrapFloat));
    asm volatile("fildl %[count]\n\ttestl %[word],%[word]\n\tjns 1f\n\t"
                 "fadds %[correction]\n1:\tfstps %[bits]"
                 : [bits] "=m"(bits)
                 : [count] "m"(count), [word] "r"(count), [correction] "m"(*correction)
                 : "cc", "st");
    return bits;
}
}

struct PostRacePursuitScreen::PursuitFrame {
    PostRacePursuitScreen* owner;
    void* allocation;
    volatile int stage = -1;
};

void PostRacePursuitScreen::AppendDatum(ArrayScroller* list, void* datum) {
    void* const link = Opaque(datum != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(datum) + 4u) : nullptr);
    auto* const fields = static_cast<volatile ArrayScroller*>(list);
    void* const previous = fields->data.previous;
    void* const head = &list->data;
    // The native null-allocation path performs both head stores before
    // its first null-link store. Volatile accesses keep that order.
    At<void*>(previous, 0) = link;
    fields->data.previous = link;
    At<void*>(link, 4) = previous;
    At<void*>(link, 0) = head;
    if (fields->selected == nullptr) list->SelectDatum(datum, 0);
}

void* PostRacePursuitScreen::MakeCounterRow(unsigned kind, unsigned key,
                                           unsigned valueAddress) {
    void* const storage = ::nfs::memory::runtime::Allocate(0x2c);
    if (storage == nullptr) return nullptr;
    // Native reads the counter after allocation. Only the first counter
    // already contains float bits; the other five are signed integers.
    unsigned bits;
    if (kind == 1u) {
        bits = *reinterpret_cast<volatile unsigned*>(valueAddress);
    } else {
        const int count = *reinterpret_cast<volatile int*>(valueAddress);
        const volatile float value = static_cast<float>(count);
        bits = Bits(value);
    }
    return ConstructDatum(storage, kind, key, bits, 0, 0);
}

void NFS_THISCALL PostRacePursuitScreen::SetupPursuit(PostRacePursuitScreen* self) {
    PursuitFrame state{self, nullptr};
    platform::RunWithRuntimeCleanup(BuildPursuit, ReleasePursuit, &state);
}
void PostRacePursuitScreen::ReleasePursuit(void* payload) {
    auto& state = *static_cast<PursuitFrame*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) CleanupAllocation(state.allocation, NFS_AT(rdata_008A26CC), 0);
}
void PostRacePursuitScreen::BuildPursuit(void* payload) {
    auto& state = *static_cast<PursuitFrame*>(payload);
    auto* const list = &state.owner->scroller;
    AppendDatum(list, MakeCounterRow(1, 0x4d64888du, NFS_ADDR(CurrentPursuitData().duration)));
    AppendDatum(list, MakeCounterRow(0, 0xa999f6e2u, NFS_ADDR(CurrentPursuitData().damagedPoliceVehicles)));
    AppendDatum(list, MakeCounterRow(0, 0x23f6e732u, NFS_ADDR(CurrentPursuitData().immobilizedPoliceVehicles)));
    AppendDatum(list, MakeCounterRow(0, 0x0291c816u, NFS_ADDR(CurrentPursuitData().spikeStripsDodged)));
    AppendDatum(list, MakeCounterRow(0, 0x29daba15u, NFS_ADDR(CurrentPursuitData().roadblocksDodged)));
    AppendDatum(list, MakeCounterRow(0, 0xd9bb7d2du, NFS_ADDR(CurrentPursuitData().costToState)));

    void* const storage = ::nfs::memory::runtime::Allocate(0x2c);
    state.allocation = storage;
    state.stage = 0;
    void* datum = nullptr;
    if (storage != nullptr) {
        auto* const tracker = race::InfractionTracker::Current();
        const unsigned counted = tracker->CountKinds();
        const unsigned value = UnsignedCountBits(counted);
        datum = ConstructDatum(storage, 0, 0xb7dfff96u, value, 0, 0);
    }
    state.stage = -1;
    AppendDatum(list, datum);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a2610, nfs::frontend::PostRacePursuitScreen::SetupPursuit);
NFS_DIAGNOSTIC_CODE(0x005a2610, nfs::frontend::PostRacePursuitScreen::SetupPursuit);
