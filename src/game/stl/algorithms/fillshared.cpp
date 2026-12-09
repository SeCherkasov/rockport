#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::b16 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b16


namespace nfs::stl {

// =========================================================== unknown ====

using nfs::b16::At;

// 0x005D54A0. The same shape over pointers: `count` slots all take the one
// object the holder points at, and its reference count at +0 goes up once per
// slot written.
//
// The answer is eax as the original leaves it, and it is not a value the
// original picks on purpose: the empty path returns with eax still holding the
// count, and every other path with the shared pointer of the last slot
// written. Keep that physical EAX result at this entry.
void* FillShared_5d54a0(void* out, unsigned count, void* holder) {
    void* answer = reinterpret_cast<void*>(count);
    if (count == 0u) {
        return answer;
    }
    char* cursor = static_cast<char*>(out);
    for (unsigned left = count; left != 0u; --left) {
        if (cursor != nullptr) {
            void* const shared = At<void*>(holder, 0);
            At<int>(shared, 0) += 1;
            At<void*>(cursor, 0) = shared;
            answer = shared;
        }
        cursor += 4;
    }
    return answer;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005d54a0, nfs::stl::FillShared_5d54a0);
NFS_DIAGNOSTIC_CODE(0x005d54a0, nfs::stl::FillShared_5d54a0);
