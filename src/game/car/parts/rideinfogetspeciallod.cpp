#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"

// RideInfo_GetSpecialLODRangeForCarSlot, zWorld.obj.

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

// 0x00739b40: a code byte in [0x1c, 0x4b] maps to one of two shapes through a
// byte table (everything else fails); shape 1 always succeeds and zeroes
// both outputs, shape 0 asks `self` about its own state.
// The answer is a whole word, as the original's `mov eax,1` / `xor eax,eax`:
// its callers test eax, not al, and a bool left the upper bytes to chance.
int NFS_THISCALL RideInfo_GetSpecialLODRangeForCarSlot(void* self, unsigned code, int* out_a, int* out_b, unsigned char extra) {
    auto* const ride = static_cast<::nfs::frontend::RideInfo*>(self);
    static const unsigned char kCase[0x30] = {
        0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0,
        2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
        2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1,
    };
    unsigned rel = code - 0x1Cu;
    if (rel > 0x2Fu) {
        return 0;
    }
    unsigned kase = kCase[rel];
    if (kase == 1) {
        *out_a = 0;
        *out_b = 0;
        return 1;
    }
    if (kase == 2) {
        return 0;
    }

    void* shape = At<void*>(self, 8);
    if (shape != nullptr) {
        unsigned char mode = ride->field_30c;
        if (mode == 2) {
            *out_a = 0;
            *out_b = 0;
            return 1;
        }
        if (mode == 1) {
            *out_a = 0;
        } else {
            *out_a = (extra == 0) ? 2 : 1;
        }
        *out_b = (code != 0x2Bu) ? 4 : 2;
        return 1;
    }
    if (code != 0x2Bu) {
        return 0;
    }
    *out_a = (extra != 0) ? At<int>(self, 0x10) : 0;
    *out_b = 2;
    return 1;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00739b40, nfs::sweep03::RideInfo_GetSpecialLODRangeForCarSlot);
NFS_DIAGNOSTIC_CODE(0x00739b40, nfs::sweep03::RideInfo_GetSpecialLODRangeForCarSlot);
