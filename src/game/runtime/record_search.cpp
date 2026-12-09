#include "game/runtime/record_search.h"
#include <cstdint>
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::runtime {
void* SortedRecordSearch::Find(const void* key, void* records, unsigned count,
                              unsigned width, Compare* compare) {
    volatile RecordSearchArguments arguments{key, records, count, width, compare};
    return FindBorrowed(&arguments);
}
void* SortedRecordSearch::FindBorrowed(volatile RecordSearchArguments* arguments) {
    // Native cursors use unsigned x86 addresses. In particular an empty
    // range and middle-width must not form C++ pointers outside the array.
    std::uintptr_t low = reinterpret_cast<std::uintptr_t>(arguments->records);
    std::uintptr_t high = (std::uintptr_t{arguments->count} - 1u) * arguments->width;
    high += reinterpret_cast<std::uintptr_t>(arguments->records);
    while (low <= high) {
        const unsigned half = arguments->count >> 1;
        if (half == 0) {
            if (arguments->count == 0) break;
            const void* const key = arguments->key;
            Compare* const compare = arguments->compare;
            return compare(key, reinterpret_cast<void*>(low)) == 0
                ? reinterpret_cast<void*>(low) : nullptr;
        }
        const unsigned step = (arguments->count & 1u) != 0 ? half : half - 1u;
        const std::uintptr_t middle = low + std::uintptr_t{step} * arguments->width;
        const void* const key = arguments->key;
        Compare* const compare = arguments->compare;
        const int answer = compare(key, reinterpret_cast<void*>(middle));
        if (answer == 0) return reinterpret_cast<void*>(middle);
        if (answer < 0) {
            high = middle - arguments->width;
            arguments->count = (arguments->count & 1u) != 0 ? half : half - 1u;
        } else {
            low = middle + arguments->width;
            arguments->count = half;
        }
    }
    return nullptr;
}
}  // namespace nfs::runtime

#if defined(__i386__)
NFS_DIAGNOSTIC_CODE(0x0085d840, nfs::runtime::SortedRecordSearch::Find);
#endif
