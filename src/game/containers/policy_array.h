#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::array {

// Policy callbacks operate on this binary prefix, including embedded arrays.
struct __attribute__((may_alias)) Array {
    void** vtable;
    unsigned* data;
    unsigned capacity;
    int count;

    using AllocateFn = unsigned* NFS_THISCALL(Array*, unsigned, unsigned);
    using DeallocateFn = void NFS_THISCALL(Array*, unsigned*, unsigned);
    using GrowToFn = unsigned NFS_THISCALL(Array*, unsigned);
    using CapacityNoticeFn = void NFS_THISCALL(Array*, unsigned);

    template <class Policy>
    void Reserve(unsigned wanted, unsigned limit) {
        if (wanted <= capacity || wanted > limit) {
            return;
        }
        reinterpret_cast<CapacityNoticeFn*>(vtable[5])(this, wanted);

        const unsigned old_capacity = capacity;
        unsigned* const old_data = data;
        int remaining = count;
        if (remaining < 0 || static_cast<unsigned>(remaining) > old_capacity ||
            (remaining != 0 && old_data == nullptr)) {
            return;
        }

        unsigned* const buffer =
            reinterpret_cast<AllocateFn*>(vtable[1])(this, wanted, 0x10);
        if (buffer == nullptr) {
            return;
        }
        data = buffer;
        capacity = wanted;
        if (old_data == buffer) {
            return;
        }

        count = 0;
        if (remaining > 0) {
            const unsigned* source = old_data;
            do {
                Policy::Add(this, source);
                ++source;
                --remaining;
            } while (remaining != 0);
        }
        if (old_data != nullptr) {
            reinterpret_cast<DeallocateFn*>(vtable[2])(this, old_data,
                                                     old_capacity);
        }
    }

    template <class Policy>
    void Add(const unsigned* value) {
        if (value == nullptr || count < 0 ||
            static_cast<unsigned>(count) >= 0x3fffffffu) {
            return;
        }
        // Capture before Reserve can release an aliased input allocation.
        const unsigned entry = *value;
        if (static_cast<unsigned>(count) >= capacity) {
            const unsigned wanted = reinterpret_cast<GrowToFn*>(vtable[3])(
                this, static_cast<unsigned>(count) + 1);
            Policy::Reserve(this, wanted);
        }
        if (data == nullptr || static_cast<unsigned>(count) >= capacity) {
            return;
        }
        unsigned* const dest = data + count;
        *dest = entry;
        ++count;
    }

    template <class Policy>
    Array* Construct() {
        data = nullptr;
        capacity = 0;
        count = 0;
        vtable = reinterpret_cast<void**>(Policy::kVtable.Address());
        Policy::Reserve(this, Policy::kInitial);
        return this;
    }

    // DWORD-array operations; the element block and allocation policy stay owned
    // by this container. Erasing moves words without destroying or freeing them.
    unsigned* EraseRange(unsigned* first, unsigned* last);
    unsigned* RemoveValues(unsigned value);

    // Drop trivial elements while retaining the data and allocation policy.
    void ClearTrivialElements() {
        if (count > 0) {
            count = 0;
        }
    }

    void Release();
};
static_assert(sizeof(Array) == 0x10);
static_assert(offsetof(Array, vtable) == 0x00);
static_assert(offsetof(Array, data) == 0x04);
static_assert(offsetof(Array, capacity) == 0x08);
static_assert(offsetof(Array, count) == 0x0c);

}  // namespace nfs::array
