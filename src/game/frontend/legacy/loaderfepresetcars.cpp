#include "game/frontend/original_data/frontend_preset_car_ring.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// LoaderFEPresetCars, zWorld.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x00748090: bulk-attach count/656 fixed 0x290-byte records to the front of
// the sentinel list rooted at 0x9b2bf4, magic-multiply verified as division
// by 656.
bool LoaderFEPresetCars(void* descriptor) {
    if (At<unsigned>(descriptor, 0) != 0x30220u) {
        return false;
    }
    unsigned count = At<unsigned>(descriptor, 4) / 656u;
    unsigned char* node = static_cast<unsigned char*>(descriptor) + 8;
    for (unsigned i = 0; i < count; ++i) {
        unsigned char* old_head = *reinterpret_cast<unsigned char**>(NFS_AT_INT(frontendPresetCarRing, 0x4));
        At<unsigned char*>(old_head, 0) = node;
        *reinterpret_cast<unsigned char**>(NFS_AT_INT(frontendPresetCarRing, 0x4)) = node;
        At<unsigned char*>(node, 4) = old_head;
        At<unsigned>(node, 0) = NFS_AT(frontendPresetCarRing);
        node += 0x290;
    }
    return true;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00748090, nfs::sweep03::LoaderFEPresetCars);
NFS_DIAGNOSTIC_CODE(0x00748090, nfs::sweep03::LoaderFEPresetCars);
