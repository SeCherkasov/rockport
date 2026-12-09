#include "game/attrib/instances/attrib.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "game/attrib/instances/gruntimeinstance.h"
#include "core/original_data/shared/objects.h"

// 0x005E2850 -- find one entry of a sorted table by a key that has had its low
// bits thrown away.
//
// The key does not go in whole. `MeasureKeyWidth_5f2f60` (keywidth.cpp) works
// out, once per class, how many low bits of a key can be dropped while every
// key the class answers to still stays apart, and leaves that count in the
// object at +0x5C. Here it is read back from the object at 0x0091E00C and used
// as a shift: `mov ecx,[ecx+0x5c]` and `shr edx,cl` at 0x005E285E. What is left
// is moved up by a byte and the caller's byte is dropped into the hole, so one
// table serves several of whatever that byte counts:
//
//     probe = ((*key >> width) << 8) | selector
//
// The table is the pair of fields at +0x1A and +0x1C -- a half-word count and
// an array of eight-byte entries, key first and value second -- and it is
// sorted by that same composite key, which is what makes the halving search
// below legitimate. The comparison is unsigned (`jbe`, `jae`), so the top bit
// of a hash is a magnitude here and not a sign.
//
// A miss answers nought, and so does an empty table: `dec ecx` on the
// zero-extended count leaves -1, and the `js` at 0x005E2877 takes the same way
// out as the exhausted search.

namespace nfs::attrib {
namespace {

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

// The runtime object every gameplay class is asked through; readers.cpp and
// handlelookup.cpp know it by the same address.

struct TableEntry {
    unsigned key;
    void* value;
};

}  // namespace

void* NFS_THISCALL FindByTrimmedKey_5e2850(const void* self,
                                           const unsigned* key,
                                           unsigned char selector) {
    auto* const gruntime_instance = static_cast<const ::nfs::attrib::GRuntimeInstance*>(self);
    const void* const runtime = ::nfs::attrib::GameplayManager::Current();
    const unsigned width = At<unsigned>(runtime, 0x5c);

    const unsigned probe = ((*key >> width) << 8) | selector;

    int low = 0;
    int high = static_cast<int>(gruntime_instance->field_1a) - 1;
    const TableEntry* const entries = At<const TableEntry*>(self, 0x1c);

    while (low <= high) {
        // `lea eax,[ecx+edi*1]` and `sar eax,1`: the sum of the two ends,
        // halved. Both are counts of a half-word table, so the sum cannot
        // overflow and the arithmetic shift is the ordinary halving.
        const int middle = (high + low) >> 1;
        const unsigned found = entries[middle].key;
        if (probe > found) {
            low = middle + 1;
        } else if (probe < found) {
            high = middle - 1;
        } else {
            return entries[middle].value;
        }
    }
    return nullptr;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e2850, nfs::attrib::FindByTrimmedKey_5e2850);
NFS_DIAGNOSTIC_CODE(0x005e2850, nfs::attrib::FindByTrimmedKey_5e2850);
