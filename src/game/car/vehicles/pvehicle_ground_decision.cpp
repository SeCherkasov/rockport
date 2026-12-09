#include "game/attrib/collections/shared_surface_storage.h"
#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/original_data/shared/objects.h"

#include <new>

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

using FindTaskFn = void** NFS_THISCALL(void* tree, void** result,
                                     const unsigned* key);
using OwnerFn = void* NFS_THISCALL(void* self);
using CountFn = unsigned NFS_THISCALL(void* self);
using ItemFn = void* NFS_THISCALL(void* self, unsigned index);
using PositionFn = const float* NFS_THISCALL(void* self);

// The native invocation reuses its lookup output for the height output.
// Keep all three borrowed cells alive through the complete operation.
struct GroundDecisionScratch {
    unsigned key;
    unsigned managerWord;
    union {
        void* entry;
        float height;
    };
};
static_assert(sizeof(GroundDecisionScratch) == 0xc);
static_assert(offsetof(GroundDecisionScratch, key) == 0);
static_assert(offsetof(GroundDecisionScratch, managerWord) == 4);
static_assert(offsetof(GroundDecisionScratch, entry) == 8);
static_assert(offsetof(GroundDecisionScratch, height) == 8);

}  // namespace

// 0x00680840: complete decision; physical EAX/EDX are not a C++ reply.
void NFS_THISCALL PVehicle::UpdateGroundDecision(void* self) {
    auto* const vehicle = static_cast<PVehicle*>(self);
    auto* const at = static_cast<unsigned char*>(self);
    GroundDecisionScratch scratch;
    // Start the output pointer lifetime without initializing its original bits.
    ::new (static_cast<void*>(&scratch.entry)) void*;
    scratch.key = NFS_OBJ(bss_0092C658);
    ::nfs::CodeAt<FindTaskFn>(0x0067d270u)(
        at + 0x90, &scratch.entry, &scratch.key);

    if (scratch.entry != vehicle->field_94) {
        void* const value = At<void*>(scratch.entry, 0x10);
        if (value != nullptr && At<unsigned char>(value, 0x2d) == 0) {
            void* const owner = Slot<OwnerFn>(at + 0x2c, 0x4c)(at + 0x2c);
            if (At<unsigned>(owner, 0x38) !=
                Global<unsigned>(::nfs::attrib::SharedSurfaceCollectionAddress())) {
                vehicle->field_188 = 0;
                return;
            }

            void* const list = vehicle->field_f0;
            if (list == nullptr) {
                vehicle->field_188 = 1;
                return;
            }

            unsigned matches = 0;
            unsigned index = 0;
            if (Slot<CountFn>(list, 0x8)(list) != 0) {
                do {
                    void* const current = vehicle->field_f0;
                    void* const item = Slot<ItemFn>(current, 0x44)(current, index);
                    if (At<unsigned>(item, 0x4) ==
                        Global<unsigned>(::nfs::attrib::SharedSurfaceCollectionAddress())) {
                        ++matches;
                    }
                    void* const again = vehicle->field_f0;
                    ++index;
                    if (index >= Slot<CountFn>(again, 0x8)(again)) {
                        break;
                    }
                } while (true);
            }
            vehicle->field_188 = static_cast<unsigned char>(matches >= 2u);
            return;
        }
    }

    scratch.height = 0.0f;
    scratch.key = 0;
    scratch.managerWord = 3;
    const float* const position = Slot<PositionFn>(at + 0x2c, 0x60)(at + 0x2c);
    const unsigned char hasGround =
        ::nfs::world::WCollisionMgr::HeightAtPoint(position, &scratch.height, nullptr);
    vehicle->field_188 = static_cast<unsigned char>(hasGround == 0);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00680840, nfs::car::PVehicle::UpdateGroundDecision);
NFS_DIAGNOSTIC_CODE(0x00680840, nfs::car::PVehicle::UpdateGroundDecision);
