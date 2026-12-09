#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089d784.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PlaceElementCentre_525050(void* element, float across, float down);
}  // namespace nfs::frontend



// PlaceBothElements, zFe.obj.

namespace nfs::frontend {
namespace {

// 0x00525050 nfs::frontend::PlaceElementCentre_525050.
using PlaceFn = void(void*, float, float);

}  // namespace

// 0x0052F7F0. Put both of the object's elements -- the one at +0xC and the one
// at +0x3C -- at the same point.
void NFS_THISCALL PlaceBothElements_52f7f0(void* self, const float* point) {
    auto* const object = static_cast<::nfs::frontend::Class_0089D784*>(self);
    ::nfs::Named<PlaceFn>(&::nfs::frontend::PlaceElementCentre_525050)(object->field_c, point[0],
                                        point[1]);
    ::nfs::Named<PlaceFn>(&::nfs::frontend::PlaceElementCentre_525050)(object->field_3c, point[0],
                                        point[1]);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052f7f0, nfs::frontend::PlaceBothElements_52f7f0);
NFS_DIAGNOSTIC_CODE(0x0052f7f0, nfs::frontend::PlaceBothElements_52f7f0);
