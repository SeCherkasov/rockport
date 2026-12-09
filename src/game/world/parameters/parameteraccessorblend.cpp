#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/parameters/parameteraccessorblend.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep19 {
}  // namespace nfs::sweep19



// ParameterAccessorBlend, zWorld.obj.

// zWorld.obj: a blending parameter accessor capturing its layer's data.

namespace nfs::world {

void NFS_THISCALL Destroy_75a650(void*);

__attribute__((force_align_arg_pointer))
void NFS_THISCALL ParameterAccessorBlend::DestroyEntry(ParameterAccessorBlend* accessor) {
    static_cast<volatile ParameterAccessorBlend*>(accessor)->field_0 = NFS_AT(parameterBlendDispatch);
    Destroy_75a650(accessor);
}

namespace {
__attribute__((naked, noipa, no_icf))
ParameterAccessorBlend* NFS_THISCALL DeleteBlend(ParameterAccessorBlend*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(
        &ParameterAccessorBlend::DestroyEntry, &memory::runtime::Release);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

long double Wide(float value) {
    return value;
}


}  // namespace

// 0x0074B670, 239 bytes. ParameterAccessorBlend::CaptureData. Without a
// layer +0xC or a buffer +0x1C the data +0x18 is cleared. The layer's data
// for the two stack words (0x0074B5C0) is copied whole into the buffer the
// first time (size: the layer info +8's +0x1C; +0x20 then set); later each
// of the info's +0x20 fields (count re-read each step) with a type (layer
// +0xC, -1 without) and a non-negative offset (layer +0x10) is blended by
// the third word t: a float (type 0) as (1 - t) * old + t * new narrowed,
// an int (type 1) the same through _ftol. +0x18 then points at the buffer.
// Thiscall, `ret 0xc`.
using Capture74b670DataFn = unsigned char* NFS_THISCALL(void* layer,
                                                        unsigned first,
                                                        unsigned second);

void NFS_THISCALL CaptureData_74b670(void* self, unsigned first,
                                     unsigned second, float blend) {
    auto* const blendObject = static_cast<::nfs::world::ParameterAccessorBlend*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    unsigned char* const layer = blendObject->field_c;
    if (layer == nullptr || At<void*>(at, 0x1c) == nullptr) {
        At<unsigned>(at, 0x18) = 0;
        return;
    }
    unsigned char* const source = ::nfs::CodeAt<Capture74b670DataFn>(0x0074b5c0u)(
        layer, first, second);
    if (blendObject->field_20 == 0) {
        void* const info = At<void*>(layer, 0x8);
        const unsigned size = info != nullptr ? At<unsigned>(info, 0x1c) : 0;
        ::nfs::CopyBlock(At<void*>(at, 0x1c), source, size);
        blendObject->field_20 = 1;
        At<void*>(at, 0x18) = At<void*>(at, 0x1c);
        return;
    }
    for (int index = 0;; ++index) {
        unsigned char* const current = blendObject->field_c;
        void* const info = At<void*>(current, 0x8);
        const int count = info != nullptr ? At<int>(info, 0x20) : 0;
        if (index >= count) {
            break;
        }
        const int* const types = At<const int*>(current, 0xc);
        const int type = types != nullptr ? types[index] : -1;
        const int* const offsets = At<const int*>(current, 0x10);
        if (offsets == nullptr || offsets[index] < 0) {
            continue;
        }
        const int offset = offsets[index];
        unsigned char* const target = At<unsigned char*>(at, 0x1c) + offset;
        if (type == 0) {
            const long double kept =
                (Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - blend) *
                At<float>(target, 0x0);
            const float mixed =
                kept + Wide(blend) * At<float>(source + offset, 0x0);
            ::nfs::StoreWord(target, 0x0, mixed);
        } else if (type == 1) {
            const long double kept =
                (Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - blend) *
                static_cast<long double>(At<int>(target, 0x0));
            const long double taken =
                static_cast<long double>(At<int>(source + offset, 0x0)) *
                blend;
            ::nfs::StoreWord(target, 0x0,
                             ::nfs::math::IntegerConversion::ToInt32(kept + taken));
        }
    }
    At<void*>(at, 0x18) = At<void*>(at, 0x1c);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075a6e0, nfs::world::ParameterAccessorBlend::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0075a6e0, nfs::world::ParameterAccessorBlend::DestroyEntry);
NFS_BIND_CODE(0x0075c250, nfs::world::DeleteBlend);
NFS_DIAGNOSTIC_CODE(0x0075c250, nfs::world::DeleteBlend);
NFS_BIND_CODE(0x0074b670, nfs::world::CaptureData_74b670);
NFS_DIAGNOSTIC_CODE(0x0074b670, nfs::world::CaptureData_74b670);
