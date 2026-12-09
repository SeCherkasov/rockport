#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SearchLowerBound8, zAI.obj.

namespace nfs::stl {
// 0x0042D900: lower bound over eight-byte records keyed on the leading signed word.
void SearchLowerBound8_42d900(const char** out, const char* first, const char* last,
                              const int* key) {
    const char* cursor = first;
    int count = static_cast<int>((last - first) / 8);
    if (count > 0) {
        const int wanted = *key;
        do {
            const int half = count / 2;
            if (*reinterpret_cast<const int*>(cursor + half * 8) < wanted) {
                cursor += half * 8 + 8;
                count -= half + 1;
            } else {
                count = half;
            }
        } while (count > 0);
    }
    *out = cursor;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0042d900, nfs::stl::SearchLowerBound8_42d900);
NFS_DIAGNOSTIC_CODE(0x0042d900, nfs::stl::SearchLowerBound8_42d900);
