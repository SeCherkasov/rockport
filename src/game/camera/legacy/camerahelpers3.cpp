#include "game/camera/controllers/ice_manager.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/camera/legacy/class_00895120.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double Distance3(const float* a, const float* b);
void CrossIntoFirst(float* result, const float* left, const float* right);
}  // namespace nfs::math
namespace nfs::sweep29 {
}  // namespace nfs::sweep29



// Assign, Choose, Clear, Construct and others, zCamera.obj.

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::camera

namespace nfs::camera {
namespace {// 0x0047B980, Register: thiscall, bare `ret`.
using Register480ff0Fn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x00480FF0, 21 bytes. Constructs the member at +0x4 (0x0047B980), then
// stores the vtable 0x00895120; answers `this`. Thiscall, bare `ret`.
void* NFS_THISCALL Construct_480ff0(void* self) {
    ::nfs::CodeAt<Register480ff0Fn>(0x0047b980u)(
        static_cast<unsigned char*>(self) + 0x4);
    static_cast<Class_00895120*>(self)->field_0 = ::nfs::camera::interface_tables::kActionMotion.Address();
    return self;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00480ff0, nfs::camera::Construct_480ff0);
NFS_DIAGNOSTIC_CODE(0x00480ff0, nfs::camera::Construct_480ff0);
