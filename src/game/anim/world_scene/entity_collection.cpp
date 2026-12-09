#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/world_scene/entity_collection.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::world { void* NFS_THISCALL Current_73b880(void*); }

namespace nfs::anim {
namespace {
using GetFlags = unsigned NFS_THISCALL(void*);
using GetModel = void* NFS_THISCALL(void*);
struct __attribute__((may_alias)) EntityTable {
    unsigned unknown00[3];
    GetFlags* getFlags;
    unsigned unknown10[4];
    GetModel* getModel;
};
struct __attribute__((may_alias)) PlaybackTiming {
    unsigned char unknown00[0x40];
    float volatile frameRate;
    unsigned char unknown44[0x18];
    float volatile speed;
    float volatile length;
};
struct __attribute__((may_alias)) CollectionEntity {
    EntityTable* volatile table;
    unsigned char unknown04[0x10];
    PlaybackTiming* volatile controller;
};
struct __attribute__((may_alias)) ModelElement {
    unsigned unknown00[2];
    unsigned volatile key;
};
static_assert(offsetof(EntityTable, getFlags) == 0xc);
static_assert(offsetof(EntityTable, getModel) == 0x20);
static_assert(offsetof(CollectionEntity, controller) == 0x14);
static_assert(offsetof(PlaybackTiming, frameRate) == 0x40);
static_assert(offsetof(PlaybackTiming, speed) == 0x5c);
static_assert(offsetof(PlaybackTiming, length) == 0x60);
static_assert(offsetof(ModelElement, key) == 8);

float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
}

void* AnimationEntityCollection::FindByFlags(unsigned flags) {
    const volatile unsigned word = flags;
    return FindByFlagsArgument(word);
}
void* AnimationEntityCollection::FindByFlagsArgument(const volatile unsigned& flags) {
    WorldSceneLink* const head = &entities;
    WorldSceneLink* node = entities.next;
    if (node == head) return nullptr;
    const unsigned wanted = flags;
    do {
        auto* const entity = static_cast<CollectionEntity*>(reinterpret_cast<WorldSceneEntityLink*>(node)->entity);
        EntityTable* const table = entity->table;
        if (table->getFlags(entity) == wanted) return entity;
        node = node->next;
    } while (node != head);
    return nullptr;
}

void* AnimationEntityCollection::FindByModelName(const char* name) {
    const unsigned key = str::Hash(name);
    WorldSceneLink* node = entities.previous;
    WorldSceneLink* const head = &entities;
    while (node != head) {
        auto* const entity = static_cast<CollectionEntity*>(reinterpret_cast<WorldSceneEntityLink*>(node)->entity);
        EntityTable* const firstTable = entity->table;
        if (firstTable->getModel(entity) != nullptr) {
            EntityTable* const secondTable = entity->table;
            void* const model = secondTable->getModel(entity);
            auto* const current = static_cast<ModelElement*>(world::Current_73b880(model));
            if (current->key == key) return entity;
        }
        node = node->previous;
    }
    return nullptr;
}

long double AnimationEntityCollection::LongestPlaybackDuration() {
    WorldSceneLink* const head = &entities;
    WorldSceneLink* node = entities.next;
    volatile float best = -__FLT_MAX__;
    if (node != head) {
        do {
            auto* const entity = static_cast<CollectionEntity*>(reinterpret_cast<WorldSceneEntityLink*>(node)->entity);
            PlaybackTiming* const controller = entity->controller;
            if (controller != nullptr) {
                const float length = controller->length;
                const float scale = Constant(NFS_AT(sharedFloatOneThirtieth));
                const long double numerator = static_cast<long double>(length) * scale;
                // Keep the first native wide product before the denominator loads.
                asm volatile("" :: "t"(numerator) : "memory");
                const float speed = controller->speed;
                const float frameRate = controller->frameRate;
                const long double denominator = static_cast<long double>(speed) * frameRate;
                const long double candidate = numerator / denominator;
                asm volatile("" :: "t"(candidate) : "memory");
                if (candidate > best) best = static_cast<float>(candidate);
            }
            node = node->next;
        } while (node != head);
        const float selected = best;
        const float zero = Constant(NFS_AT(sharedFloatZero));
        if (!(selected < zero)) return best;
    }
    return Constant(NFS_AT(sharedFloatZero));
}
}  // namespace nfs::anim
