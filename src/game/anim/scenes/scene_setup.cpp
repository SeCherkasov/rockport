#include "core/original_data/shared/text_tokens.h"
#include "game/sim/cinematic_storage.h"
#include "core/hash.h"
#include "game/nis/sequence_names.h"
#include "game/anim/scenes/scene_car_slots.h"
#include "game/anim/scenes/scene_actor_names.h"
#include "game/memory/pools/slotpool.h"
#include "game/anim/world_scene/entity_factory.h"
#include "game/anim/skeleton/skeleton.h"
#include "game/anim/controllers/character_controller.h"
#include "game/anim/controllers/animation_part.h"
#include "game/anim/legacy/canimscene.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Format(char*, const char*, ...); unsigned Hash(const char*); }
namespace nfs::anim {
constinit const SceneActorNameStorage sceneActorNameStorage = {
    {
        "ZPM_Car1", "ZPM_Car2", "ZPM_Car3", "ZPM_Car4",
        "ZPM_Car5", "ZPM_Car6", "ZPM_Car7", "ZPM_Car8",
        "ZPM_Cop1", "ZPM_Cop2", "ZPM_Cop3", "ZPM_Cop4",
        "ZPM_Cop5", "ZPM_Cop6", "ZPM_Cop7", "ZPM_Cop8"
    },
    {
        0x00800000u, 0x7e800000u, 0x40c90fdbu, 0x3fc90fdbu, 0x54442d18u,
        0x401921fbu, 0x54442d18u, 0x3ff921fbu
    }
};

void DumpAnimBanks();
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
struct __attribute__((may_alias)) SourceEntity {
    SourceEntity* volatile next;
    SourceEntity* volatile previous;
    unsigned volatile kind;
    unsigned volatile data;
};
struct __attribute__((may_alias)) SceneRecord {
    unsigned char unknown00[0x10];
    void* volatile definition;
    SourceEntity entities;
};
struct __attribute__((may_alias)) Definition {
    unsigned char unknown00[0x18];
    int volatile mode;
    unsigned unknown1c;
    void* volatile animation;
};
using Controller = CAnimCtrl;
static_assert(offsetof(Controller, speedWord) == 0x60);
static_assert(offsetof(Controller, channelReady) == 0x7c);
static_assert(offsetof(SceneRecord, entities) == 0x14);
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    auto* const table = *reinterpret_cast<unsigned char* volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
using Format = int(char*, const char*, ...);
using Hash = unsigned(const char*);
using Find = void* NFS_THISCALL(void*, unsigned);
using Call = void NFS_THISCALL(void*);
using Allocate = void*(void*);
using PoolFree = void(void*, void*);
using InitializeEntity = unsigned char NFS_THISCALL(void*, unsigned, void*);
using DeleteEntity = void NFS_THISCALL(void*, unsigned);
void* FindActor(const char* name) {
    void* const finder = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    const unsigned hash = ::nfs::HashString_5cc240(name);
    return Slot<Find>(finder, 8)(finder, hash);
}
void SelectCars() {
    for (int index = 0; index != 8; ++index) {
        char name[32];
        Named<Format>(&str::Format)(name, nis::kNumberedActorNames->carFormat, index + 1);
        void* const car = FindActor(name);
        if (car != nullptr) {
            SceneCarSlots()[index].number = index;
            SceneCarSlots()[index].car = car;
            Slot<Call>(car, 0x84)(car);
        }
    }
}
unsigned ChannelHash(CAnimScene* scene, const char* name, unsigned format, char* text) {
    auto* const record = static_cast<SceneRecord*>(scene->record);
    const char* const prefix = static_cast<const char*>(record->definition) + 4;
    Named<Format>(&str::Format)(text, reinterpret_cast<const char*>(format), prefix, name);
    return Named<Hash>(&str::Hash)(text);
}
}  // namespace

void CAnimScene::SetCarAnimationPositions() {
    for (unsigned index = 0; index != 16; ++index) SceneCarSlots()[index].number = -1;
    auto* const source = static_cast<SceneRecord*>(record);
    const int mode = static_cast<Definition*>(source->definition)->mode;
    if (mode == 0 || mode == 3) SelectNamedCars();
    else if (mode == 2 || mode == 4) SelectNISCars();
}
void CAnimScene::SelectNamedCars() {
    if (firstArgument != 4u) SelectCars();
}
void CAnimScene::SelectNISCars() {
    SelectCars();
    void* const lead = FindActor(nis::kNumberedActorNames->leadCop);
    if (lead != nullptr) {
        SceneCarSlots()[8].number = 8;
        SceneCarSlots()[8].car = lead;
    }
    for (int index = 9; index != 16; ++index) {
        char name[32];
        Named<Format>(&str::Format)(name, nis::kNumberedActorNames->copFormat, index - 7);
        void* const car = FindActor(name);
        if (car != nullptr) {
            SceneCarSlots()[index].number = index;
            SceneCarSlots()[index].car = car;
        }
    }
}
void CAnimScene::CreateCarAnimationControllers() {
    auto* const source = static_cast<SceneRecord*>(record);
    if (static_cast<Definition*>(source->definition)->animation == nullptr) return;
    void* const animation = SkeletonRegistry::Find(Global<volatile unsigned>(NFS_AT(data_0090DCA0)));
    if (animation == nullptr) return;
    for (unsigned index = 0; index != kSceneActorNameCount; ++index) {
        if (SceneCarSlots()[index].number == -1) continue;
        const char* const name = SceneActorNames()[index];
        char text[0x24];
        const unsigned plain = ChannelHash(this, name, NFS_AT(joinedNamesFormat), text);
        const unsigned translate = ChannelHash(this, name, NFS_AT(rdata_00893B38), text);
        const unsigned rotate = ChannelHash(this, name, NFS_AT(rdata_00893B30), text);
        if (plain == 0 || translate == 0 || rotate == 0) continue;
        void* const block = reinterpret_cast<::nfs::memory::SlotPool*>(NFS_OBJ(data_0090D9DC, .field_00))->Allocate();
        Controller* controller = nullptr;
        if (block != nullptr) controller = static_cast<Controller*>(block)->Initialize();
        controller = Opaque(controller);
        controller->key = plain;
        const unsigned flags = controller->flags;
        controller->speedWord = 0x3f000000u;
        controller->flags = flags | 8u;
        reinterpret_cast<CAnimPart*>(reinterpret_cast<unsigned>(controller) + 0x20u)->Initialize(animation);
        controller->AcquireChannel(translate, 0);
        controller->AcquireChannel(rotate, 1);
        if (controller->channelReady != 0) {
            SceneCarSlots()[index].controller = controller;
            void* const car = SceneCarSlots()[index].car;
            Slot<Call>(car, 0x80)(car);
        } else {
            if (Global<void* volatile>(NFS_AT(bss_009260D4)) != nullptr) Named<void()>(&DumpAnimBanks)();
            controller->Purge();
            controller->Cleanup();
            controller->Destroy();
            CodeAt<PoolFree>(0x00463ca0u)(NFS_OBJ(data_0090D9DC, .field_00), controller);
            SceneCarSlots()[index].controller = nullptr;
        }
    }
    FindOrAddProperty(reinterpret_cast<void*>(1u), 1);
}
void CAnimScene::CreateAnimEntities() {
    auto* const source = static_cast<SceneRecord*>(record);
    auto* const head = &source->entities;
    for (auto* node = head->next; node != head; node = node->next) {
        const unsigned kind = node->kind;
        const unsigned data = node->data;
        void* const entity = AnimationEntities::Create(static_cast<int>(kind));
        void* const space = spaceNode;
        if (Slot<InitializeEntity>(entity, 4)(entity, data, space) != 0) {
            CodeAt<void* NFS_THISCALL(void*, void*)>(0x0044c090u)(reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x14u), entity);
        } else {
            Slot<Call>(entity, 8)(entity);
            Slot<DeleteEntity>(entity, 0)(entity, 1);
        }
    }
}
}  // namespace nfs::anim
