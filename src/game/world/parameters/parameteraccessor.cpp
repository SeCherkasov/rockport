#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/parameters/parameteraccessor.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep19 {
}  // namespace nfs::sweep19



// ParameterAccessor, zWorld.obj.

namespace nfs::world {
namespace {

}  // namespace

void NFS_THISCALL ParameterAccessor::ClearCapturedData(ParameterAccessor* accessor) {
    static_cast<volatile ParameterAccessor*>(accessor)->field_18 = 0;
}

// 0x0074B640, 43 bytes. ParameterAccessor::CaptureData: the offset of the
// cell at the two coordinates in the layer at +0xC
// (ParameterMapLayer::GetParameterData 0x0074B5C0, thiscall on the layer,
// `ret 0x8`) goes to +0x18, or 0 without a layer. The two floats pass as
// raw words, as the original moves them, not through the x87 stack.
// thiscall, `ret 0x8`.
using Capture74b640Fn = int NFS_THISCALL(void* layer, unsigned across,
                                         unsigned down);

void NFS_THISCALL CaptureData_74b640(void* self, unsigned across,
                                     unsigned down) {
    auto* const parameteraccessor = static_cast<::nfs::world::ParameterAccessor*>(self);
    void* const layer = parameteraccessor->field_c;
    if (layer == nullptr) {
        parameteraccessor->field_18 = 0;
        return;
    }
    parameteraccessor->field_18 =
        ::nfs::CodeAt<Capture74b640Fn>(0x0074b5c0u)(layer, across, down);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074b640, nfs::world::CaptureData_74b640);
NFS_DIAGNOSTIC_CODE(0x0074b640, nfs::world::CaptureData_74b640);

NFS_BIND_CODE(0x0073d7c0, nfs::world::ParameterAccessor::ClearCapturedData);
NFS_DIAGNOSTIC_CODE(0x0073d7c0, nfs::world::ParameterAccessor::ClearCapturedData);
