#include "game/race/original_data/objects.h"
#include "game/race/objects/gameplay_object.h"

#include "game/attrib/vaults/gameplay_manager.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
int NFS_THISCALL Sum_452440(const void*);
unsigned NFS_STDCALL MakeUniqueCollectionKey(unsigned, const char*, bool);
}

namespace nfs::race {

void GameplayObject::ResetHeader() {
    volatile GameplayObject* const object = this;
    object->vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, object));
    using FlagWord = unsigned short __attribute__((may_alias));
    *reinterpret_cast<volatile FlagWord*>(&object->flags) = 0;
    *static_cast<volatile unsigned short*>(&object->referenceCount) = 0;
    object->references = nullptr;
    object->previous = nullptr;
    object->next = nullptr;
}
struct GameplayObject::Construction {
    GameplayObject* object;
    attrib::CollectionHandle* source;
    unsigned kind;
    GameplayObject* head;
    bool copy;
    bool armed;
};
void GameplayObject::ReleaseAttributes(void* payload) {
    auto& context = *static_cast<Construction*>(payload);
    if (context.armed) {
        context.armed = false;
        context.object->attributes.Release();
    }
}
void GameplayObject::FinishConstruction(void* payload) {
    auto& context = *static_cast<Construction*>(payload);
    GameplayObject* const object = context.object;
    if (context.copy) {
        // 0x005E824D arms before the vtable and header stores.
        object->ResetHeader();
        constexpr unsigned kGameplayClass = 0x5cea9d46u;
        const unsigned key = attrib::MakeUniqueCollectionKey(kGameplayClass,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C)), true);
        const unsigned capacity = static_cast<unsigned>(attrib::Sum_452440(&object->attributes));
        attrib::CollectionHandle::CreateOwnedCollection(
            &object->attributes, kGameplayClass, key, capacity);
        attrib::CollectionHandle::CopyAttributesFrom(&object->attributes, context.source);
        const unsigned parentKey = context.source->ParentKey();
        attrib::CollectionHandle::SetParentIfWritable(&object->attributes,
            parentKey);
        context.head = GameplayObjectRegistry::Head(context.kind);
    }
    object->Link(context.kind, context.head);
    attrib::GameplayManager::Current()->RegisterObject(object);
    object->flags |= 1u;
    context.armed = false;
}
void GameplayObject::DestroyObject(void* payload) {
    auto& context = *static_cast<Construction*>(payload);
    GameplayObject* const object = context.object;
    attrib::GameplayManager::Current()->UnregisterObject(object);
    if ((object->flags & 4u) != 0) {
        memory::runtime::Release(object->references);
        object->flags &= 0xfbu;
    }
    object->flags &= 0xfdu;
    object->references = nullptr;
    object->referenceCount = 0;
    object->Unlink();
    object->flags &= 0xfeu;
    // 0x005E27DE disarms before the final handle release, so it is never repeated.
    context.armed = false;
}

GameplayObject* GameplayObject::Initialize(const unsigned* description, unsigned kind) {
    attributes.BindByKey(0x5cea9d46u, description[0], 8);
    ResetHeader();
    // The first head read precedes the native arm at 0x005E8185.
    GameplayObject* const head = GameplayObjectRegistry::Head(kind);
    Construction context{this, nullptr, kind, head, false, true};
    platform::RunWithRuntimeCleanup(FinishConstruction, ReleaseAttributes, &context);
    return this;
}

GameplayObject* GameplayObject::InitializeCopy(attrib::CollectionHandle* source, unsigned kind) {
    attributes.Initialize(nullptr, 0, nullptr);
    Construction context{this, source, kind, nullptr, true, true};
    platform::RunWithRuntimeCleanup(FinishConstruction, ReleaseAttributes, &context);
    return this;
}

void GameplayObject::Destroy() {
    vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, object));
    Construction context{this, nullptr, 0, nullptr, false, true};
    platform::RunWithRuntimeCleanup(DestroyObject, ReleaseAttributes, &context);
    attributes.Release();
}

}  // namespace nfs::race
