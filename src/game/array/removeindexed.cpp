#include "game/array/removeindexed.h"
#include "game/containers/policy_array.h"

#include "core/hook.h"

// Only the sample-list stride is instantiated here. Simulation owns the
// other native profiles in its existing index classes.
namespace nfs::array {

template <unsigned Stride>
unsigned* NFS_THISCALL __attribute__((force_align_arg_pointer))
RemoveIndexed(void* self, unsigned value, unsigned index) {
    if constexpr (Stride == 0x74u) {
        // Preserve the accepted sample-list bounds and malformed-span guard.
        if (index >= 3u) {
            return nullptr;
        }
    }
    auto* const values = reinterpret_cast<Array*>(
        static_cast<unsigned char*>(self) + index * Stride);
    unsigned* const first = values->data;
    const unsigned count = static_cast<unsigned>(values->count);
    if (count == 0u) {
        return first;
    }
    if constexpr (Stride == 0x74u) {
        const unsigned base = reinterpret_cast<unsigned>(first);
        if (first == nullptr || count > values->capacity ||
            count > 0x3fffffffu || base > 0xffffffffu - count * 4u) {
            __builtin_trap();
        }
    }
    return values->RemoveValues(value);
}

}  // namespace nfs::array

NFS_BIND_CODE(0x004c6e00, nfs::array::RemoveIndexed<0x74u>);
NFS_DIAGNOSTIC_CODE(0x004c6e00, nfs::array::RemoveIndexed<0x74u>);
