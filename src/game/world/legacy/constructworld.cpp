#include "core/original_data/shared/camera_support_tables.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00653960. Construct: the vtable, two bytes taken as arguments and two
// cleared. thiscall, two words, `this` answered.
void* NFS_THISCALL Construct_653960(void* self, unsigned char first,
                                    unsigned char second) {
    At<unsigned char>(self, 0x4) = first;
    At<unsigned>(self, 0x0) = NFS_AT(sampleStorageBaseDispatch);
    At<unsigned char>(self, 0x5) = second;
    At<unsigned char>(self, 0x6) = 0u;
    At<unsigned char>(self, 0x7) = 0u;
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00653960, nfs::world::Construct_653960);
NFS_DIAGNOSTIC_CODE(0x00653960, nfs::world::Construct_653960);
