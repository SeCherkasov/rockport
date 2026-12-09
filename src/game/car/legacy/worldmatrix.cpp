#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"

namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);;
using TransformVector_401670Fn = void(const void* vector, const void* matrix, void* out);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// WorldMatrix, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {

// Slot 0x40 of the owner -- thiscall, nothing: the packed orientation
// record (three shorts at +0x18).
using Record66b520Fn = void* NFS_THISCALL(void* self);
// 0x00401670 UMath::Rotate -- cdecl, three words.
using Rotate66b520Fn = void(const float* vector, const void* matrix,
                            float* out);

}  // namespace

// 0x0066B520, 180 bytes. World matrix of a part: the owner sits 0xB0
// below this interface; without its record the answer is false. Otherwise
// the body's quaternion at [+0xC] becomes the matrix, the record's three
// shorts scaled by 0.001 are rotated into its last row and the body's
// position at [+0xC]+0x10 is added there. thiscall, `ret 0x4`.
bool NFS_THISCALL WorldMatrix_66b520(void* self, void* matrix) {
    void* const owner = static_cast<unsigned char*>(self) - 0xB0;
    void* const record = Slot<Record66b520Fn>(owner, 0x40)(owner);
    if (record == nullptr) {
        return false;
    }
    const int x = At<short>(record, 0x18);
    const int y = At<short>(record, 0x1A);
    const int z = At<short>(record, 0x1C);
    const float scale = NFS_OBJ(earlySharedFloat0p001);
    float offset[3];
    offset[0] = static_cast<float>(static_cast<long double>(x) * scale);
    offset[1] = static_cast<float>(static_cast<long double>(y) * scale);
    offset[2] = static_cast<float>(static_cast<long double>(z) * scale);
    ::nfs::math::QuaternionToAffine(At<void*>(self, 0xC), matrix);
    float* const row = &At<float>(matrix, 0x30);
    ::nfs::Named<::nfs::math::TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(offset, matrix, row);
    const float* const position =
        &At<float>(At<void*>(self, 0xC), 0x10);
    row[0] = row[0] + position[0];
    row[1] = position[1] + row[1];
    row[2] = position[2] + row[2];
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066b520, nfs::car::WorldMatrix_66b520);
NFS_DIAGNOSTIC_CODE(0x0066b520, nfs::car::WorldMatrix_66b520);
