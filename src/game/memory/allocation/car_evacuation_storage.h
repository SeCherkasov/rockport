#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::memory {

// The relocation cursor advances through two parallel tables. Preserve the
// native distances between their words, including the following state.
struct CarEvacuationStorage {
    static constexpr unsigned kSlotCount = 8;

    volatile int retainedCount;
    int capacities[kSlotCount];
    std::uint32_t buffers[kSlotCount];
    volatile int sizeCeiling;
    std::uint32_t reservedAfterCeiling[16];
    volatile std::uint32_t relocationMarker;
    volatile std::uint32_t arenaBase;
    std::uint32_t reservedAfterArena[16];

    int ReadCapacity(unsigned index) const {
        return static_cast<int>(ReadCursorWord(offsetof(CarEvacuationStorage, capacities), index));
    }

    void* ReadBuffer(unsigned index) const {
        return reinterpret_cast<void*>(
            ReadCursorWord(offsetof(CarEvacuationStorage, buffers), index));
    }

    void* ArenaBase() const { return reinterpret_cast<void*>(arenaBase); }

    static CarEvacuationStorage& Shared();

private:
    std::uint32_t ReadCursorWord(std::size_t offset, unsigned index) const {
        // Native loops terminate on bytes copied, not on the slot count.
        const auto address = reinterpret_cast<std::uintptr_t>(this) + offset +
                             index * sizeof(std::uint32_t);
        return *reinterpret_cast<const volatile std::uint32_t*>(address);
    }
};

static_assert(sizeof(void*) == 4);
static_assert(offsetof(CarEvacuationStorage, retainedCount) == 0);
static_assert(offsetof(CarEvacuationStorage, capacities) == 0x04);
static_assert(offsetof(CarEvacuationStorage, buffers) == 0x24);
static_assert(offsetof(CarEvacuationStorage, sizeCeiling) == 0x44);
static_assert(offsetof(CarEvacuationStorage, relocationMarker) == 0x88);
static_assert(offsetof(CarEvacuationStorage, arenaBase) == 0x8c);
static_assert(sizeof(CarEvacuationStorage) == 0xd0);

}  // namespace nfs::memory
