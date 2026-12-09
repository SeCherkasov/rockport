#include "game/anim/scenes/scene_dispatch_tables.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/release_transport.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/legacy/canimscene.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
void Delete_7514e0(void*);
}

namespace nfs::anim {
namespace {
using SceneStep = void NFS_THISCALL(void*, unsigned);
using DeleteSpace = void(void*);

__attribute__((naked, noipa))
void NFS_THISCALL RestoreScenePropertyBaseDispatch(SceneProperty*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(scenePropertyDispatch)) : "memory");
}

// 44CF50: publish the scene-property table before sampling the caller's
// flag byte. This storage comes from the runtime heap, like its allocation.
__attribute__((naked, noipa))
SceneProperty* NFS_THISCALL ReleaseScenePropertyEntry(SceneProperty*, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tmovl $%c[table],(%%ecx)\n\t"
        "testb $1,8(%%esp)\n\tjz 1f\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: movl %%esi,%%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\tret $4"
        : : [table] "i"(NFS_AT(scenePropertyDispatch, 4)),
            [release] "i"(&memory::runtime::ReleaseUnspecified)
        : "memory", "cc");
}

struct __attribute__((may_alias)) OverlayDefinition {
    unsigned char unknown00[0x30];
    unsigned char volatile usesOverlay;
};
struct __attribute__((may_alias)) OverlayRecord {
    unsigned char unknown00[0x10];
    OverlayDefinition* volatile definition;
};
ScenePropertyLink* PropertyHead(CAnimScene* scene) {
    return reinterpret_cast<ScenePropertyLink*>(reinterpret_cast<unsigned>(scene) + 0x30u);
}
SceneProperty* PropertyOf(ScenePropertyLink* link) {
    return link ? reinterpret_cast<SceneProperty*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
}
void NotifyStartTime(CAnimScene& scene) {
    const unsigned timeWord = scene.startTimeWord;
    void** const table = scene.table;
    auto* const notify = reinterpret_cast<SceneStep*>(table[4]);
    notify(&scene, timeWord);
}
}  // namespace

void CAnimScene::SetState(unsigned wanted) { SetStateArgument(wanted); }
void CAnimScene::StartPlayback() {
    StartPlaybackEntry(this);
}

unsigned CAnimScene::SeekToEnd() {
    const unsigned time = endTimeWord;
    void** const currentTable = table;
    // This virtual operation transports a raw F32 word and returns physical EAX.
    using Seek = unsigned NFS_THISCALL(void*, unsigned);
    return reinterpret_cast<Seek*>(currentTable[4])(this, time);
}

unsigned CAnimScene::GetSceneKind() const {
    struct __attribute__((may_alias)) Definition {
        unsigned char unknown00[0x18];
        unsigned volatile kind;
    };
    struct __attribute__((may_alias)) Record {
        unsigned char unknown00[0x10];
        Definition* volatile definition;
    };
    auto* const source = static_cast<Record*>(record);
    auto* const definition = source->definition;
    return definition->kind;
}

void CAnimScene::SetStateArgument(const volatile unsigned& wantedWord) {
    const int current = playbackState;
    if (current == 0) {
        const unsigned wanted = wantedWord;
        if (wanted != 2u) return;
        NotifyStartTime(*this);
        BindToGame();
        playbackState = 2;
    } else if (current == 1 || current == 2) {
        const unsigned wanted = wantedWord;
        if (wanted == 0u) {
            playbackState = 0;
            UnBind();
            NotifyStartTime(*this);
        } else if (current == 1 && wanted == 2u) {
            playbackState = 2;
        } else if (current == 2 && wanted == 1u) {
            playbackState = 1;
        }
    }
}

bool CAnimScene::Unload() {
    ClearAnimEntities();
    ClearCarControllers();
    void* const space = spaceNode;
    Named<DeleteSpace>(&world::Delete_7514e0)(space);
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090D9E8)) = 0;
    auto* const currentRecord = static_cast<OverlayRecord*>(record);
    OverlayDefinition* const definition = currentRecord->definition;
    if (definition->usesOverlay != 0) {
        world::DeactivateVisibleSectionOverlay(
            &::nfs::world::VisibleSectionManager::Shared());
    }
    return true;
}

SceneProperty* CAnimScene::FindProperty(void* key) { return FindPropertyArgument(key); }
SceneProperty* CAnimScene::FindPropertyArgument(void* const volatile& keyWord) {
    ScenePropertyLink* const first = firstProperty;
    SceneProperty* node = PropertyOf(first);
    void* const key = keyWord;
    SceneProperty* const stop = PropertyOf(PropertyHead(this));
    while (node != stop) {
        if (node->key == key) return node;
        node = PropertyOf(node->link.next);
    }
    return nullptr;
}
void* CAnimScene::FindOrAddProperty(void* key, unsigned kind) {
    return FindOrAddPropertyArgument(key, kind);
}
void* CAnimScene::FindOrAddPropertyArgument(void* key, const volatile unsigned& kindWord) {
    SceneProperty* const found = FindProperty(key);
    if (found != nullptr) return found;
    auto* const block = static_cast<SceneProperty*>(::nfs::memory::runtime::Allocate(0x14u));
    ScenePropertyLink* link = nullptr;
    if (block != nullptr) {
        const unsigned value = *reinterpret_cast<const volatile unsigned char*>(&kindWord);
        block->table = reinterpret_cast<void**>(NFS_AT(scenePropertyDispatch, 4));
        block->key = key;
        block->value = value;
        link = &block->link;
    }
    ScenePropertyLink* const tail = lastProperty;
    ScenePropertyLink* const head = PropertyHead(this);
    tail->next = link;
    lastProperty = link;
    link->previous = tail;
    link->next = head;
    // Existing entries return a block; new entries return its link at +4.
    return link;
}

void CAnimScene::SetTime(unsigned timeWord) { SetTimeArgument(timeWord); }
void CAnimScene::SetTimeArgument(const volatile unsigned& timeWord) {
    const unsigned capturedTime = timeWord;
    SceneEntityLink* node = lastEntity;
    auto* const head = reinterpret_cast<SceneEntityLink*>(reinterpret_cast<unsigned>(this) + 0x14u);
    while (node != head) {
        void* const entity = node->entity;
        void** const table = *reinterpret_cast<void** volatile*>(entity);
        auto* const setTime = reinterpret_cast<SceneStep*>(table[5]);
        setTime(entity, capturedTime);
        node = node->previous;
    }
    ReleaseCarSlots(capturedTime);
    const unsigned finalTime = timeWord;
    elapsedTimeWord = finalTime;
    previousStepWord = 0;
}

bool CAnimScene::IsPaused() const { return playbackState == 1; }
unsigned CAnimScene::GetConfiguration() const { return configuration; }
unsigned char CAnimScene::IsStartPending() const { return pendingStart; }
float CAnimScene::GetElapsedTime() const { return elapsedTime; }
float CAnimScene::GetStartTime() const { return startTime; }
float CAnimScene::GetEndTime() const { return endTime; }
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044cf50, nfs::anim::ReleaseScenePropertyEntry);
NFS_DIAGNOSTIC_CODE(0x0044cf50, nfs::anim::ReleaseScenePropertyEntry);

NFS_BIND_CODE(0x0044cf30,
    nfs::memory::DeleteOwnedStorage<0x0044cf30, &nfs::anim::RestoreScenePropertyBaseDispatch>);
NFS_DIAGNOSTIC_CODE(0x0044cf30,
    nfs::memory::DeleteOwnedStorage<0x0044cf30, &nfs::anim::RestoreScenePropertyBaseDispatch>);
