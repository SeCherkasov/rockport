#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/scenes/scene_car_slots.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/controllers/character_controller.h"
#include "game/anim/legacy/canimscene.h"

#include "core/original.h"
#include "game/math/transforms/transform.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void CopyMatrix4x4_444fe0(void*, const void*); }
namespace nfs::sweep06 { void Shuffle_45ecf0(void*, void*, void*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::anim {
constinit SceneCarSlotTable detail::sceneCarSlots{};

namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void* volatile>(object, 0);
    return At<Fn* volatile>(table, offset);
}
using CarController = CAnimCtrl;
struct __attribute__((may_alias)) Definition {
    unsigned char unknown00[0x28];
    int volatile firstFrame;
    int volatile lastFrame;
};
struct __attribute__((may_alias)) Record {
    unsigned char unknown00[0x10];
    Definition* volatile definition;
};
static_assert(offsetof(CarController, cursorWord) == 0x68);
SceneCarSlot* FirstSlot() { return SceneCarSlots(); }
SceneCarSlot* EndSlot() { return FirstSlot() + kSceneCarSlotCount; }
using CarAction = void NFS_THISCALL(void*, unsigned);
using CarCall = void NFS_THISCALL(void*);
using VectorAction = void NFS_THISCALL(void*, void*);
using BlendAction = void NFS_THISCALL(void*, float);
using Place = unsigned char NFS_THISCALL(void*, void*, unsigned, unsigned);
using Copy = void(void*, const void*);
using Multiply = void(void*, void*, void*);
using Find = void* NFS_THISCALL(void*, unsigned);
void* FindCarInterface(SceneCarSlot* slot, unsigned code) {
    void* const car = slot->car;
    return Named<Find>(&nfs::stl::SortedFindValue8)(At<void*>(car, 4), CodeAddress(code));
}
void ResetPose(SceneCarSlot* slot) {
    auto* const controller = static_cast<CarController*>(slot->controller);
    if (controller != nullptr) controller->cursorWord = 0;
}
}  // namespace

bool CAnimScene::BindToGame() {
    if (bound == 0) {
        auto* const source = static_cast<Record*>(record);
        pendingStart = 1;
        auto* const definition = source->definition;
        startTime = static_cast<float>(static_cast<long double>(definition->firstFrame) *
                                       NFS_OBJ(sharedFloatOneThirtieth));
        endTime = static_cast<float>(static_cast<long double>(definition->lastFrame) *
                                     NFS_OBJ(sharedFloatOneThirtieth));
        BindCars();
        bound = 1;
    }
    return true;
}

void CAnimScene::BindCars() {
    SceneProperty* const enabled = FindProperty(reinterpret_cast<void*>(1u));
    if (enabled == nullptr || enabled->value == 0) return;
    for (auto* slot = FirstSlot(); slot < EndSlot(); ++slot) {
        if (slot->number < 0) continue;
        void* const car = slot->car;
        Slot<CarAction>(car, 0x94)(car, 0);
        void* const mover = FindCarInterface(slot, 0x004039f0u);
        if (mover != nullptr) {
            unsigned vector[3] = {};
            Slot<VectorAction>(mover, 0x60)(mover, vector);
            Slot<VectorAction>(mover, 0x64)(mover, vector);
        }
        void* const blend = FindCarInterface(slot, 0x00403f90u);
        if (blend != nullptr) {
            Slot<BlendAction>(blend, 0x24)(blend, 1.0f);
            Slot<CarAction>(blend, 0x18)(blend, 0);
            Slot<BlendAction>(blend, 0x1c)(blend, 1.0f);
        }
    }
}

void CAnimScene::UnbindCars() {
    SceneProperty* const enabled = FindProperty(reinterpret_cast<void*>(1u));
    if (enabled != nullptr && enabled->value != 0) {
        SceneProperty* const again = FindProperty(reinterpret_cast<void*>(1u));
        if (again != nullptr) again->value = 0;
        else FindOrAddProperty(reinterpret_cast<void*>(1u), 0);
    }
    auto* const upperCars = FirstSlot() + 8;
    for (auto* slot = FirstSlot(); slot < EndSlot(); ++slot) {
        if (slot->number < 0) continue;
        void* const car = slot->car;
        Slot<CarAction>(car, 0xc0)(car, 0);
        if (slot >= upperCars) {
            void* const again = slot->car;
            Slot<CarCall>(again, 0x84)(again);
        }
    }
}

void CAnimScene::ClearCarControllers() {
    for (auto* slot = FirstSlot(); slot < EndSlot(); ++slot) {
        auto* const controller = static_cast<CarController*>(slot->controller);
        if (controller != nullptr) {
            void* const samples = controller->samples;
            controller->poseSource = nullptr;
            if (samples != nullptr) {
                ::nfs::memory::runtime::Release(samples);
                controller->samples = nullptr;
            }
            void* const matrices = controller->matrices;
            controller->matrixCount = 0;
            if (matrices != nullptr) {
                using FreeBlock = void(void*, unsigned);
                auto* const freeBlock = ::nfs::anim::ReadAnimationReleaser<FreeBlock, true>();
                freeBlock(matrices, 0x40);
                controller->matrices = nullptr;
            }
            controller->unknown30 = 0;
            static_cast<CAnimCtrl*>(slot->controller)->Cleanup();
            void* const again = slot->controller;
            if (again != nullptr) {
                static_cast<CAnimCtrl*>(again)->Destroy();
                CodeAt<void(void*, void*)>(0x00463ca0u)(NFS_OBJ(data_0090D9DC).field_00, again);
            }
            slot->controller = nullptr;
        }
        slot->placementCount = 0;
        slot->number = -1;
    }
}

void CAnimScene::PlaceCar(unsigned index, void* controller, unsigned timeWord) {
    const volatile unsigned words[] = {index, reinterpret_cast<unsigned>(controller), timeWord};
    PlaceCarArguments(words);
}
void CAnimScene::PlaceCarArguments(const volatile unsigned* words) {
    auto* const controller = reinterpret_cast<CarController*>(words[1]);
    alignas(16) float matrix[16];
    Named<Copy>(&nfs::math::CopyMatrix4x4_444fe0)(matrix, controller->matrices + 0x40);
    Named<Multiply>(&nfs::sweep06::Shuffle_45ecf0)(matrix, &initialMatrix, matrix);
    Named<Multiply>(&nfs::sweep06::Shuffle_45ecf0)(matrix, &offsetMatrix, matrix);
    auto& sceneTransform = *reinterpret_cast<math::Matrix4*>(matrix);
    sceneTransform.ChangeSceneBasis(sceneTransform);
    unsigned query[2] = {0, 3};
    float height = 0;
    if (nfs::world::WCollisionMgr::HeightAtPoint(matrix + 12, &height, nullptr) != 0) {
        matrix[13] = static_cast<float>(static_cast<long double>(height) + NFS_OBJ(earlySharedFloatFive));
    }
    // Index and the final argument are loaded after the native callbacks.
    const unsigned offset = words[0] << 4;
    auto* const slot = reinterpret_cast<SceneCarSlot*>(reinterpret_cast<unsigned>(FirstSlot()) + offset);
    reinterpret_cast<unsigned char*>(query)[0] = slot->placementCount == 0;
    void* const car = FindCarInterface(slot, 0x00445650u);
    if (car != nullptr) {
        const unsigned step = words[2];
        if (Slot<Place>(car, 0x18)(car, matrix, query[0], step) == 0) slot->placementCount = ~0u;
    }
    slot->placementCount = slot->placementCount + 1u;
}

void CAnimScene::ResetCarSlots() {
    for (auto* slot = FirstSlot(); slot < EndSlot(); ++slot) slot->placementCount = 0;
    // Preserve the native eight-slot batches and callback-free reset order.
    for (unsigned first = 0; first < kSceneCarSlotCount; first += 8) {
        for (unsigned index = first; index < first + 8; ++index) {
            ResetPose(&SceneCarSlots()[index]);
        }
    }
    UpdateCars(0);
}
void CAnimScene::ReleaseCarSlots(unsigned timeWord) { ReleaseCarSlotsArgument(timeWord); }
void CAnimScene::ReleaseCarSlotsArgument(const volatile unsigned& timeWord) {
    for (auto* slot = FirstSlot(); slot < EndSlot(); ++slot) {
        auto* const controller = static_cast<CarController*>(slot->controller);
        slot->placementCount = 0;
        if (controller == nullptr) continue;
        controller->cursorWord = 0;
        controller->AdvanceWord(0);
        controller->UpdatePose(1);
    }
    UpdateCars(timeWord);
}
}  // namespace nfs::anim
