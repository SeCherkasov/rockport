#include "game/containers/pair_array.h"

namespace nfs::array::pairs {
void PairVec::Append(unsigned first, unsigned second) {
    unsigned size = static_cast<unsigned>(count);
    if (size >= capacity) {
        const unsigned wanted =
            reinterpret_cast<GrowToFn*>(vtable[3])(this, size + 1u);
        Reserve(wanted);
        size = static_cast<unsigned>(count);
    }

    unsigned* const place = data + size * 2u;
    if (place != nullptr) {
        place[0] = first;
        // Registries transport owner pointers as words; retain their complete
        // representation without imposing an integer effective type on them.
        __builtin_memcpy(place + 1, &second, sizeof(second));
        size = static_cast<unsigned>(count);
    }
    // Registration counts a computed null slot as well (424648..42464D).
    count = __builtin_bit_cast(int, size + 1u);
}

void PairVec::AddUnique(unsigned first, unsigned second) {
    unsigned* const begin = data;
    const unsigned size = static_cast<unsigned>(count);
    unsigned* const end = begin + size * 2u;
    for (unsigned* pair = begin; pair != end; pair += 2) {
        if (pair[1] == second && pair[0] == first) return;
    }

    if (size >= capacity) {
        const unsigned wanted =
            reinterpret_cast<GrowToFn*>(vtable[3])(this, size + 1u);
        Reserve(wanted);
    }

    // Policies may change the allocation and count. Read both only after
    // growth, then publish the two words before reloading the final count.
    const unsigned tally = static_cast<unsigned>(count);
    unsigned* const place = data + tally * 2u;
    unsigned bumped = tally;
    if (place != nullptr) {
        place[0] = first;
        place[1] = second;
        bumped = static_cast<unsigned>(count);
    }
    // Retail 4EBD10 counts the entry even when its computed slot is null.
    count = static_cast<int>(bumped + 1u);
}

void PairVec::Reserve(unsigned wanted) {
    if (wanted <= this->capacity) {
        return;
    }
    reinterpret_cast<CapacityNoticeFn*>(this->vtable[5])(this, wanted);

    const unsigned old_capacity = this->capacity;
    unsigned* const old_data = this->data;
    int remaining = this->count;

    unsigned* const buffer =
        reinterpret_cast<AllocateFn*>(this->vtable[1])(this, wanted, 0x10);
    this->data = buffer;
    this->capacity = wanted;
    if (old_data == buffer) {
        return;
    }

    this->count = 0;
    if (remaining > 0) {
        const unsigned* source = old_data;
        do {
            if (static_cast<unsigned>(this->count) >= this->capacity) {
                const unsigned wanted =
                    reinterpret_cast<GrowToFn*>(this->vtable[3])(
                        this, static_cast<unsigned>(this->count) + 1);
                Reserve(wanted);
            }
            unsigned* const dest = this->data + this->count * 2;
            if (dest != nullptr) {
                dest[0] = source[0];
                dest[1] = source[1];
            }
            ++this->count;
            source += 2;
            --remaining;
        } while (remaining != 0);
    }
    if (old_data != nullptr) {
        reinterpret_cast<DeallocateFn*>(this->vtable[2])(this, old_data,
                                                         old_capacity);
    }
}
}  // namespace nfs::array::pairs
