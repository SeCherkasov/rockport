#pragma once

namespace nfs::memory {

struct SlotPool;
static_assert(sizeof(SlotPool*) == 4);

// Cleanup entries receive the cell address so they can reload a pool after
// a destructor. Slot selects the named cell in either address contract.
template <SlotPool*& (*Slot)()>
struct PublishedPoolSlot {
    static __attribute__((always_inline)) unsigned Address() {
        return reinterpret_cast<unsigned>(&Slot());
    }
};

}  // namespace nfs::memory
