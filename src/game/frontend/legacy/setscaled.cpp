#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089ec78.h"
#include "core/original_data/shared/objects.h"

// SetScaled, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x0050D9F0, 30 bytes. Stores into [this] the truncation (_ftol
// 0x007C4B80) of value * [0x00893718] + [0x008933D4], taken wide: no
// rounding store before the call. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL SetScaled_50d9f0(void* self, float value) {
    // self is the part at +0x1180 of a Class_0089EC78: its only caller,
    // 0x0055D360, passes its own this plus 0x1180 in ecx (0x0055D8A1).
    auto* const obj = reinterpret_cast<Class_0089EC78*>(
        static_cast<unsigned char*>(self) - 0x1180);
    const long double wide =
        static_cast<long double>(value) * NFS_OBJ(sharedFloat4000) +
        NFS_OBJ(sharedGeneralHalf);
    obj->field_1180 = ::nfs::math::IntegerConversion::ToInt32(wide);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050D9F0, nfs::frontend::SetScaled_50d9f0);
NFS_DIAGNOSTIC_CODE(0x0050D9F0, nfs::frontend::SetScaled_50d9f0);
