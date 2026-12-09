#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"

// IsListed, zAI.obj.

namespace nfs::ai {
namespace {
template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00417FD0. A linear scan of the word array held at 0x0090D664, whose count
// stands at 0x0090D66C. The original answers through `setne` on the comparison
// of the cursor with the end, which is the same as answering whether the value
// was met.
bool IsListed_417fd0(unsigned value) {
    const unsigned* const begin = Global<const unsigned*>(NFS_AT(data_0090D660, __builtin_offsetof(::nfs::copy::Data_0090D660, field_04)));
    const unsigned* const end = begin + NFS_OBJ(data_0090D660, .field_0C);
    for (const unsigned* cursor = begin; cursor != end; ++cursor) {
        if (*cursor == value) {
            return true;
        }
    }
    return false;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00417fd0, nfs::ai::IsListed_417fd0);
NFS_DIAGNOSTIC_CODE(0x00417fd0, nfs::ai::IsListed_417fd0);
