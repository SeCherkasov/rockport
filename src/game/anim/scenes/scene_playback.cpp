#include "game/anim/scenes/scene_car_slots.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/anim/controllers/character_controller.h"
#include "game/anim/directory/scene_name_directory.h"
#include "game/anim/legacy/canimscene.h"

#include "core/original.h"
#include "game/nis/original_data/objects.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void** Table(void* object) { return *reinterpret_cast<void** volatile*>(object); }
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Fn*>(*reinterpret_cast<void** volatile*>(
        reinterpret_cast<unsigned char*>(Table(object)) + offset));
}
using QueryByte = unsigned char NFS_THISCALL(void*);
using QueryWord = unsigned NFS_THISCALL(void*);
using QueryTime = long double NFS_THISCALL(void*);
using RawStep = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) SceneDefinition {
    unsigned char unknown00[0x18];
    int volatile state;
};
struct __attribute__((may_alias)) SceneRecord {
    unsigned char unknown00[0x10];
    SceneDefinition* volatile definition;
};
static_assert(sizeof(SceneEntityLink) == 0xc);
}  // namespace

void CAnimScene::UpdateTime(unsigned timeWord) { UpdateTimeArgument(timeWord); }
void CAnimScene::UpdateTimeArgument(const volatile unsigned& timeWord) {
    if (Slot<QueryByte>(this, 0x1c)(this) == 0) {
        if (playbackState == 1) UpdateCars(0u);
        return;
    }
    if (Global<volatile int>(NFS_AT(data_0090DA70)) != 0) {
        char name[0x40];
        const unsigned key = Slot<QueryWord>(this, 0)(this);
        AnimationSceneDirectory::CopySceneName(
            static_cast<AnimationSceneDirectory*>(SceneChunk37060()), key, name);
    }
    auto* const sentinel = reinterpret_cast<SceneEntityLink*>(&field_14);
    auto* node = lastEntity;
    while (node != sentinel) {
        void* const entity = node->entity;
        const unsigned step = previousStepWord;
        Slot<RawStep>(entity, 0x18)(entity, step);
        node = node->previous;
    }
    auto* const sceneRecord = static_cast<SceneRecord*>(record);
    auto* const definition = sceneRecord->definition;
    const int state = definition->state;
    if (state == 0 || state == 2 || state == 4) {
        volatile float length = Slot<QueryTime>(this, 0x28)(this);
        const long double position = Slot<QueryTime>(this, 0x24)(this);
        if (position < length) {
            const unsigned char advanced = Slot<QueryByte>(this, 8)(this);
            if (state == 0 && advanced != 0) pendingStart = 0;
        }
    }
    // Preserve the native load order and the one final F32 rounding.
    const long double elapsed = elapsedTime;
    const unsigned incoming = timeWord;
    long double sum = elapsed + previousStep;
    asm volatile("" : "+t"(sum) :: "memory");
    previousStepWord = incoming;
    elapsedTime = static_cast<float>(sum);
}

void CAnimScene::UpdateCars(unsigned timeWord) { UpdateCarsArgument(timeWord); }
void CAnimScene::UpdateCarsArgument(const volatile unsigned& timeWord) {
    SceneProperty* const enabled = FindProperty(reinterpret_cast<void*>(1u));
    if (enabled == nullptr || enabled->value == 0) return;
    SceneProperty* const stopAtEnd = FindProperty(reinterpret_cast<void*>(2u));
    if (stopAtEnd != nullptr && stopAtEnd->value != 0 && elapsedTime > endTime) {
        UnbindCars();
        return;
    }
    const unsigned step = timeWord;
    auto& slots = SceneCarSlots();
    for (unsigned index = 0; index < kSceneCarSlotCount; ++index) {
        const auto& slot = slots[index];
        void* const controller = slot.controller;
        if (controller == nullptr || slot.number < 0) continue;
        static_cast<CAnimCtrl*>(controller)->AdvanceWord(step);
        static_cast<CAnimCtrl*>(controller)->UpdatePose(1u);
        PlaceCar(index, controller, step);
    }
}
}  // namespace nfs::anim
