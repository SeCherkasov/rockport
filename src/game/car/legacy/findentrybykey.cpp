#include "core/hook.h"
#include "core/original.h"

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

inline unsigned char* Bytes(void* p) { return static_cast<unsigned char*>(p); }

}  // namespace

namespace nfs::car {

// 0x0066A6A0 -- find the entry whose key matches, inside a run named by a
// descriptor. thiscall, two stack arguments, `ret 0x8`.
//
// The descriptor is not the object: it carries a signed half-word index at
// `+0x1e` and a byte count at `+0x16`, and the run itself lives in the object
// at `self + 0x10 + index*0x30`. The original builds that offset as
// `index*3 << 4` (0x0066A6BB and 0x0066A6BE), which is 0x30 per entry.
//
// Both guards answer null: a negative index (`jl` at 0x0066A6AC, so the
// half-word is read with its sign) and a count of zero. The key sits at
// `+0x28` of an entry and is compared as a whole word.
void* NFS_THISCALL FindEntryByKey_66a6a0(void* self, const void* descriptor,
                                         int key) {
    const short index = At<short>(descriptor, 0x1eu);
    if (index < 0) { return nullptr; }
    const int count = At<unsigned char>(descriptor, 0x16u);
    if (count <= 0) { return nullptr; }

    unsigned char* entry = Bytes(self) + 0x10 + index * 0x30;
    for (int seen = 0; seen < count; ++seen) {
        if (At<int>(entry, 0x28u) == key) { return entry; }
        entry += 0x30;
    }
    return nullptr;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066a6a0, nfs::car::FindEntryByKey_66a6a0);
NFS_DIAGNOSTIC_CODE(0x0066a6a0, nfs::car::FindEntryByKey_66a6a0);
