#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::dead {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005AE600, 140 bytes. Grows an array of 12-byte records (count at +0x0,
// block at +0x4) by one, leaving an uninitialised gap at index `at`: a new
// block of (count+1)*12 bytes (0x652AD0) receives the old records in order,
// the destination skipping one record when its index reaches `at` (tested
// once per source record); the count is incremented, the old block freed
// (0x652B10) and the new one stored. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL InsertGap_5ae600(void* self, int at) {
    using AllocFn = void*(unsigned);
    unsigned* const fresh = static_cast<unsigned*>(
        ::nfs::memory::runtime::Allocate((At<int>(self, 0x0) + 1) * 12u));
    unsigned* target = fresh;
    int slot = 0;
    for (int index = 0; index < At<int>(self, 0x0); ++index) {
        if (slot == at) {
            ++slot;
            target += 3;
        }
        const unsigned* const source =
            At<unsigned*>(self, 0x4) + index * 3;
        target[0] = source[0];
        target[1] = source[1];
        target[2] = source[2];
        ++slot;
        target += 3;
    }
    const int count = At<int>(self, 0x0) + 1;
    void* const old = At<void*>(self, 0x4);
    At<int>(self, 0x0) = count;
    ::nfs::memory::runtime::Release(old);
    At<unsigned*>(self, 0x4) = fresh;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x005ae600, nfs::dead::InsertGap_5ae600);
NFS_DIAGNOSTIC_CODE(0x005ae600, nfs::dead::InsertGap_5ae600);
