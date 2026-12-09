#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// SetScaled, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x00733260, 34 bytes. The argument times the float at 0x00893718 plus
// the float at 0x008933D4, kept wide, goes through _ftol (0x007C4B80) and
// the integer is stored at +0x125C. thiscall, `ret 0x4`.
void NFS_THISCALL SetScaled_733260(void* self, float value) {
    const long double scaled =
        static_cast<long double>(value) * NFS_OBJ(sharedFloat4000) +
        NFS_OBJ(sharedGeneralHalf);
    At<int>(self, 0x125c) = ::nfs::math::IntegerConversion::ToInt32(scaled);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00733260, nfs::world::SetScaled_733260);
NFS_DIAGNOSTIC_CODE(0x00733260, nfs::world::SetScaled_733260);
