#include "game/containers/vector_storage.h"
#include "game/memory/pools/fast_memory.h"
#include <bit>

namespace nfs::containers {
__attribute__((noipa))
unsigned* VectorStorage::AccumulateElementCount(
    const void* first, const void* last, unsigned* total,
    unsigned elementShift) {
    unsigned delta = reinterpret_cast<unsigned>(last) -
                     reinterpret_cast<unsigned>(first);
    // Native holds both iterator words and subtracts before reading total.
    asm volatile("" : "+r"(delta) : : "memory");
    unsigned previous = *static_cast<volatile unsigned*>(total);
    asm volatile("" : "+r"(previous) : : "memory");
    const int elements = std::bit_cast<int>(delta) >> elementShift;
    const unsigned sum = previous + std::bit_cast<unsigned>(elements);
    *static_cast<volatile unsigned*>(total) = sum;
    return total;
}

void VectorStorage::Release(unsigned elementShift, const char* tag) {
    volatile VectorStorage& storage = *this;
    void* const buffer = storage.first;
    if (buffer != nullptr) {
        const unsigned bytes =
            (reinterpret_cast<unsigned>(storage.end) -
             reinterpret_cast<unsigned>(buffer)) & (0xffffffffu << elementShift);
        memory::FastMem::Global().Free(buffer, bytes, tag);
    }
    storage.first = nullptr;
    storage.last = nullptr;
    storage.end = nullptr;
}
}  // namespace nfs::containers
