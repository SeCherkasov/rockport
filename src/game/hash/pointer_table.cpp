#include "game/hash/pointer_table.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include <cstddef>

namespace nfs::hash {

struct PointerTableLayout {
    static_assert(offsetof(PointerTable, slots_) == 0x00);
    static_assert(offsetof(PointerTable, capacity_) == 0x04);
    static_assert(offsetof(PointerTable, size_) == 0x08);
    static_assert(offsetof(PointerTable, flags_) == 0x0c);
};

bool PointerTable::Slot::Matches(unsigned low, unsigned high) const {
    return (Empty() ? 0u : keyLow) == low &&
           (Empty() ? 0u : keyHigh) == high;
}

void PointerTable::Slot::Clear() {
    keyLow = 0;
    keyHigh = 0;
    value = this;
}

// 0x0065dbc0 also tests the final slot after the probe budget is exhausted.
unsigned PointerTable::FindSlot(unsigned low, unsigned high) const {
    if (size_ == 0) return capacity_;
    unsigned index = low % capacity_;
    const unsigned probes = slots_[index].probeCount;
    for (unsigned turn = 0; turn < probes && !slots_[index].Matches(low, high); ++turn) {
        index = (index + 1u) % capacity_;
    }
    return slots_[index].Matches(low, high) ? index : capacity_;
}

void* PointerTable::Find(unsigned low, unsigned high) const {
    if ((low | high) == 0) return nullptr;
    const unsigned index = FindSlot(low, high);
    if (index >= capacity_ || slots_[index].Empty()) return nullptr;
    return slots_[index].value;
}

// 0x0065dc60. Probe counts belong to the home slot, not the stored entry.
bool PointerTable::Insert(unsigned low, unsigned high, void* value) {
    if (size_ == capacity_) Rehash(capacity_);
    const unsigned capacity = capacity_;
    unsigned index = low % capacity;
    const unsigned home = index;
    unsigned walked = 0;
    if (!slots_[index].Empty()) {
        for (;;) {
            if (slots_[index].Matches(low, high)) return false;
            index = (index + 1u) % capacity;
            ++walked;
            if (slots_[index].Empty()) break;
        }
    }
    Slot* const slot = slots_ + index;
    if (slot != nullptr) {
        slot->keyLow = low;
        slot->keyHigh = high;
        slot->value = value;
    }
    if (slots_[home].probeCount < walked) slots_[home].probeCount = walked;
    if (walked > (flags_ >> 1)) flags_ = (flags_ & 1u) | (walked * 2u);
    ++size_;
    return true;
}

bool PointerTable::InsertAndRehash(unsigned low, unsigned high, void* value) {
    const bool inserted = Insert(low, high, value);
    if ((flags_ & ~1u) > 0x20u) Rehash(capacity_);
    return inserted;
}

// 0x0065cab0 deliberately rehashes at the requested capacity, including when
// insertion asks for the current capacity. It does not choose a growth policy.
void PointerTable::Rehash(unsigned capacity) {
    if (capacity == 0) return;
    do {
        Slot* const previous = slots_;
        const unsigned previousCapacity = capacity_;
        capacity_ = capacity;
        size_ = 0;
        flags_ &= 1u;
        slots_ = static_cast<Slot*>(memory::Alloc(capacity * sizeof(Slot), nullptr));
        Rebuild(previous, previousCapacity, true);
    } while ((flags_ & ~1u) > 0x20u);
}

void PointerTable::Rebuild(Slot* previous, unsigned count, bool release) {
    for (unsigned index = 0; index < capacity_; ++index) {
        Slot* const slot = slots_ + index;
        if (slot != nullptr) {
            slot->Clear();
            slot->probeCount = 0;
        }
    }
    if (previous == nullptr) return;
    for (unsigned index = 0; index < count; ++index) {
        Slot& slot = previous[index];
        if (!slot.Empty()) Insert(slot.keyLow, slot.keyHigh, slot.value);
    }
    if (release) memory::Free(previous, count * sizeof(Slot), nullptr);
}

// 0x0065dee0 closes a hole without moving the probe counters with the values.
unsigned PointerTable::CloseGap(unsigned home, unsigned hole) {
    unsigned run = home;
    if (home == hole && slots_[hole].probeCount == 0) {
        unsigned budget = flags_ >> 1;
        unsigned probe = (capacity_ - budget + hole) % capacity_;
        while (slots_[probe].probeCount < budget) {
            if (budget == 0) break;
            probe = (probe + 1u) % capacity_;
            --budget;
        }
        if (budget == 0) return ~0u;
        run = probe;
    }
    const unsigned length = slots_[run].probeCount;
    const unsigned last = (run + length) % capacity_;
    if (hole != last) {
        Slot& source = slots_[last];
        Slot& destination = slots_[hole];
        destination.keyLow = source.keyLow;
        destination.keyHigh = source.keyHigh;
        destination.value = source.value;
        source.Clear();
    }
    unsigned farthest = 0;
    if (length > 1) {
        const unsigned capacity = capacity_;
        for (unsigned step = 1; step < length; ++step) {
            const Slot& probe = slots_[(step + run) % capacity];
            const unsigned key = probe.Empty() ? 0u : probe.keyLow;
            if (key % capacity == run) farthest = step;
        }
    }
    slots_[run].probeCount = farthest;
    const unsigned longest = flags_ >> 1;
    if (length == longest && slots_[hole].probeCount < longest && farthest < length) {
        flags_ &= 1u;
        for (unsigned index = 0; index < capacity_; ++index) {
            if ((flags_ >> 1) >= longest) break;
            if (slots_[index].probeCount > (flags_ >> 1)) {
                flags_ = slots_[index].probeCount * 2u | (flags_ & 1u);
            }
        }
    }
    return last;
}

void* PointerTable::Take(unsigned index) {
    if (index >= capacity_ || slots_[index].Empty()) return nullptr;
    Slot& slot = slots_[index];
    void* const value = slot.value;
    const unsigned low = slot.keyLow;
    slot.Clear();
    const unsigned home = low % capacity_;
    --size_;
    unsigned hole = CloseGap(home, index);
    while (hole < capacity_) hole = CloseGap(hole, hole);
    return value;
}

void PointerTable::Release() {
    if ((flags_ & 1u) == 0) {
        memory::Free(slots_, capacity_ * sizeof(Slot), nullptr);
        slots_ = nullptr;
        capacity_ = 0;
    }
    size_ = 0;
    flags_ &= 1u;
}

unsigned NFS_THISCALL ReleaseRunSlot_65dee0(void* self, unsigned home, unsigned hole) {
    return static_cast<PointerTable*>(self)->CloseGap(home, hole);
}

}  // namespace nfs::hash

namespace nfs::stl {
void NFS_THISCALL Reseat_65cab0(void* self, unsigned count) {
    static_cast<hash::PointerTable*>(self)->Rehash(count);
}
void NFS_THISCALL Rebuild_65e080(void* self, void* blocks, unsigned count,
                              unsigned char release) {
    static_cast<hash::PointerTable*>(self)->Rebuild(
        static_cast<hash::PointerTable::Slot*>(blocks), count, release != 0);
}
void* NFS_THISCALL Take_65ede0(void* self, unsigned index) {
    return static_cast<hash::PointerTable*>(self)->Take(index);
}
bool NFS_THISCALL Insert_65dc60(void* self, unsigned low, unsigned high, void* value) {
    return static_cast<hash::PointerTable*>(self)->Insert(low, high, value);
}
bool NFS_THISCALL Insert_65eb00(void* self, unsigned low, unsigned high, void* value) {
    return static_cast<hash::PointerTable*>(self)->InsertAndRehash(low, high, value);
}
void NFS_THISCALL Add_65fa60(void* self, unsigned low, unsigned high, void* value) {
    static_cast<hash::PointerTable*>(self)->InsertAndRehash(low, high, value);
}
}  // namespace nfs::stl

namespace nfs::sweep23 {
unsigned NFS_THISCALL FindSlot_65dbc0(void* self, unsigned low, unsigned high) {
    return static_cast<hash::PointerTable*>(self)->FindSlot(low, high);
}
}  // namespace nfs::sweep23

NFS_BIND_CODE(0x0065dee0, nfs::hash::ReleaseRunSlot_65dee0);
NFS_DIAGNOSTIC_CODE(0x0065dee0, nfs::hash::ReleaseRunSlot_65dee0);
NFS_BIND_CODE(0x0065cab0, nfs::stl::Reseat_65cab0);
NFS_DIAGNOSTIC_CODE(0x0065cab0, nfs::stl::Reseat_65cab0);
NFS_BIND_CODE(0x0065e080, nfs::stl::Rebuild_65e080);
NFS_DIAGNOSTIC_CODE(0x0065e080, nfs::stl::Rebuild_65e080);
NFS_BIND_CODE(0x0065ede0, nfs::stl::Take_65ede0);
NFS_DIAGNOSTIC_CODE(0x0065ede0, nfs::stl::Take_65ede0);
NFS_BIND_CODE(0x0065dc60, nfs::stl::Insert_65dc60);
NFS_DIAGNOSTIC_CODE(0x0065dc60, nfs::stl::Insert_65dc60);
NFS_BIND_CODE(0x0065eb00, nfs::stl::Insert_65eb00);
NFS_DIAGNOSTIC_CODE(0x0065eb00, nfs::stl::Insert_65eb00);
NFS_BIND_CODE(0x0065fa60, nfs::stl::Add_65fa60);
NFS_DIAGNOSTIC_CODE(0x0065fa60, nfs::stl::Add_65fa60);
NFS_BIND_CODE(0x0065dbc0, nfs::sweep23::FindSlot_65dbc0);
NFS_DIAGNOSTIC_CODE(0x0065dbc0, nfs::sweep23::FindSlot_65dbc0);
