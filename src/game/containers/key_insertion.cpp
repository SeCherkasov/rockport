#include "game/containers/key_insertion.h"
#include "game/stl/algorithms/range_rotation.h"
#include <cstdint>

namespace nfs::containers {
namespace {
using KeyWord = unsigned __attribute__((may_alias));
// The native tag words are unused; these profiles share two mutation-only owners.
using RotateRange = void(void*, void*, void*);
enum class KeyOrder { Unsigned, Signed };

unsigned ReadKey(std::uintptr_t position) {
    return *reinterpret_cast<const volatile KeyWord*>(position);
}
bool Before(unsigned key, unsigned other, KeyOrder order) {
    if (order == KeyOrder::Signed) {
        return static_cast<std::int32_t>(key) < static_cast<std::int32_t>(other);
    }
    return key < other;
}
void* Pointer(std::uintptr_t position) {
    return reinterpret_cast<void*>(position);
}

// The first key is the sentinel for the unguarded backward walk. Capture
// the current key once, before any rotation can change the underlying range.
__attribute__((noipa))
void SortRange(std::uintptr_t first, std::uintptr_t last, unsigned width,
               KeyOrder order, RotateRange* rotate) {
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    if (first == last) {
        return;
    }
    std::uintptr_t current = first + width;
    if (current == last) {
        return;
    }
    do {
        const std::uintptr_t after = current + width;
        const unsigned key = ReadKey(current);
        if (Before(key, ReadKey(first), order)) {
            if (first != current && current != after) {
                rotate(Pointer(first), Pointer(current), Pointer(after));
            }
        } else {
            std::uintptr_t previous = current - width;
            if (Before(key, ReadKey(previous), order)) {
                std::uintptr_t place;
                do {
                    place = previous;
                    previous -= width;
                } while (Before(key, ReadKey(previous), order));
                if (place != current && current != after) {
                    rotate(Pointer(place), Pointer(current), Pointer(after));
                }
            }
        }
        current = after;
    } while (current != last);
}

}  // namespace

void KeyInsertion::SortTypeHandlers(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 8,
              KeyOrder::Unsigned, &::nfs::stl::RotatePairs);
}

void KeyInsertion::SortGameplayEntries(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 8,
              KeyOrder::Unsigned, &::nfs::stl::RotatePairs);
}

void KeyInsertion::SortAudioEffects(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 8,
              KeyOrder::Unsigned, &::nfs::stl::RotatePairs);
}

void KeyInsertion::SortResolvers(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 8,
              KeyOrder::Unsigned, &::nfs::stl::RotatePairs);
}

void KeyInsertion::SortBuiltins(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 8,
              KeyOrder::Unsigned, &::nfs::stl::RotatePairs);
}

void KeyInsertion::SortGameplayKeys(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 4,
              KeyOrder::Unsigned, &::nfs::stl::RotateWords);
}

void KeyInsertion::SortGameplayRecords(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 4,
              KeyOrder::Unsigned, &::nfs::stl::RotateWords);
}

void KeyInsertion::SortRelocations(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 4,
              KeyOrder::Signed, &::nfs::stl::RotateWords);
}

void KeyInsertion::SortRequestWords(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 4,
              KeyOrder::Unsigned, &::nfs::stl::RotateWords);
}

void KeyInsertion::SortPursuitWords(void* first, void* last) {
    SortRange(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), 4,
              KeyOrder::Unsigned, &::nfs::stl::RotateWords);
}
}  // namespace nfs::containers
