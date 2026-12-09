#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"



// TireRadius, zPhysics.obj.

namespace nfs::attrib {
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

namespace {// 0x0045A430 Attrib::Instance::~Instance -- thiscall, bare `ret`.

}  // namespace

namespace {
// 0x006269B0 Attrib::DefaultDataArea -- cdecl, one word.

}  // namespace

namespace {

// 0x00407510 Attrib::Gen::tires::tires -- thiscall, `ret 0xc`.
using Tires66bf20Fn = void* NFS_THISCALL(void* self, const void* key,
                                         unsigned second, void* third);

}  // namespace

// 0x0066BF20, 128 bytes. Tire radius from an instance's tires attribute
// (0xBD38D1CA, 12 default bytes): the front or rear column (the flag
// false picks index 1) of the rim diameter at +0x28 * 0.01 * the aspect
// at +0x40 * 0.002, plus the section at +0x30 * 0.0254. cdecl, two words;
// the sum is left wide in st(0).
long double TireRadius_66bf20(void* instance, unsigned char front) {
    const unsigned* key = static_cast<const unsigned*>(
        static_cast<const CollectionHandle*>(instance)->ValuePointer(0xBD38D1CAu, 0u));
    if (key == nullptr) {
        key = static_cast<const unsigned*>(DefaultValuePtr(0xCu));
    }
    alignas(4) unsigned char tires[0x14];
    void* const bound =
        ::nfs::CodeAt<Tires66bf20Fn>(0x00407510u)(tires, key, 0u, nullptr);
    const unsigned column = front == 0 ? 1u : 0u;
    void* const layout = At<void*>(bound, 0x8);
    const float section = At<float>(layout, 0x30 + column * 4u);
    const float aspect = At<float>(layout, 0x40 + column * 4u);
    const float rim = At<float>(layout, 0x28 + column * 4u);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(tires));
    return static_cast<long double>(rim) * NFS_OBJ(earlySharedFloat0p01) *
               aspect * NFS_OBJ(sharedNumeric0p002) +
           static_cast<long double>(section) * NFS_OBJ(rdata_008A9388);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066bf20, nfs::attrib::TireRadius_66bf20);
NFS_DIAGNOSTIC_CODE(0x0066bf20, nfs::attrib::TireRadius_66bf20);
