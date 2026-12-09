#include "game/car/physics/vehicle_registries.h"
#include "core/hash.h"
#include "game/car/physics/model_lifetime.h"
#include "game/memory/pools/fast_memory.h"
#include "game/render/models/scene_model.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashUpper(const char* text);
}  // namespace nfs::str
namespace nfs::sweep01 {
void* NFS_THISCALL LookupInLists_681340(void* self, unsigned key);
}  // namespace nfs::sweep01



// Make, zPhysics.obj.

// A scenery-bound physics object factory from zPhysicsBehaviors.obj.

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

}  // namespace

// 0x00681410, 304 bytes. cdecl, two stack words (name, attribute key), bare
// `ret`; answers the made object or 0.
//
// Refuses (0) while the count at 0x0092D944 is above 0x8F8 or the one at
// 0x0092C670 above 12 (both unsigned `ja`). Otherwise the name is hashed by
// bStringHashUpper (0x00460BC0, cdecl) and stringhash32 (0x005CC240), the
// scenery hierarchy looked up by the first hash (0x0072E9B0, cdecl), and
// the second hash (by value) looked up through 0x00681340 (thiscall on
// 0x0092C5B8, `ret 0x4`). No entry, or an entry whose count +0x4 is below 1
// (signed `jl`), refuses. An eModel on the frame (0x18 bytes, +0x8 and
// +0xC cleared first) is set up by eModel::Init (0x00506AF0, thiscall,
// `ret 0x4`) with the upper hash; when its +0xC stays null the hash becomes
// 0x0C7395A8. An Attrib::Instance on the frame is built by 0x006708B0
// (thiscall, `ret 0xC`) from the second argument, 0, 0. 0xEC bytes from
// gFastMem (FastMem_Alloc 0x005D29D0, `ret 0x8`, no name) are built by
// 0x0067BAA0 (thiscall, `ret 0x10`) with the hash, the entry + 0x10, the
// instance's word +0x4 and the hierarchy. The instance is destroyed
// (0x0045A430) and the model released (eModel::UnInit, 0x00501480), both
// thiscall with a bare `ret`, and the object (0 when not allocated) is the
// answer.
using Make681410TextHashFn = unsigned(const char* text);
using Make681410SceneryFn = void*(unsigned hash);
using Make681410LookupFn = void* NFS_THISCALL(void* self, unsigned hash);
using Make681410InstanceFn = void* NFS_THISCALL(void* self, unsigned key,
                                                int a, int b);

void* Make_681410(const char* name, unsigned key) {
    if (static_cast<unsigned>(NFS_OBJ(worldModelRegistry, .descriptor.count)) > 0x8f8u ||
        NFS_OBJ(bss_0092C670) > 0xcu) {
        return nullptr;
    }
    unsigned hash = ::nfs::Named<Make681410TextHashFn>(&::nfs::str::HashUpper)(name);
    const unsigned name32 = ::nfs::HashString_5cc240(name);
    void* const scenery = ::nfs::CodeAt<Make681410SceneryFn>(0x0072e9b0u)(hash);
    void* const listed = ::nfs::Named<Make681410LookupFn>(&::nfs::sweep01::LookupInLists_681340)(
        reinterpret_cast<void*>(NFS_AT(bss_0092C5B8)), name32);
    if (listed == nullptr || At<int>(listed, 0x4) < 1) {
        return nullptr;
    }
    void* const entry = static_cast<unsigned char*>(listed) + 0x10;

    unsigned model[6];
    model[2] = 0;
    model[3] = 0;
    reinterpret_cast<::nfs::render::SceneModel*>(model)->Initialize(hash);
    if (model[3] == 0) {
        hash = 0x0c7395a8u;
    }
    unsigned instance[5];
    CodeAt<Make681410InstanceFn>(0x006708b0u)(instance, key, 0, 0);
    auto* made = static_cast<PlaceableSceneryModel*>(
        memory::FastMem::Global().Allocate(sizeof(PlaceableSceneryModel), nullptr));
    if (made != nullptr)
        made = PlaceableSceneryModel::Construct(made, hash, entry, instance[1], scenery);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
    reinterpret_cast<::nfs::render::SceneModel*>(model)->Release();
    return made;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00681410, nfs::car::Make_681410);
NFS_DIAGNOSTIC_CODE(0x00681410, nfs::car::Make_681410);
