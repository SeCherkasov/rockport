#include "game/memory/runtime_memory.h"
#include "game/anim/resources/scene_sources.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) Chunk {
    unsigned volatile tag;
    unsigned volatile length;
};
using DeleteSource = void NFS_THISCALL(void*, unsigned);

SceneSourceLink* Registry() {
    return reinterpret_cast<SceneSourceLink*>(NFS_AT(data_0090DABC));
}

__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
containers::RingLinks* NFS_THISCALL DrainAnimationSceneSourceRegistry(void* storage) {
    return static_cast<containers::IntrusiveObjectList*>(storage)->Clear();
}

void ReleaseAnimationSceneSourceRegistry() { DrainAnimationSceneSourceRegistry(Registry()); }

int InitializeAnimationSceneSourceRegistry() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(Registry()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseAnimationSceneSourceRegistry);
}
AnimationSceneSource* SourceFromLink(void* link) {
    const unsigned word = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<AnimationSceneSource*>(word != 0 ? word - 4u : 0u);
}
AnimationSceneSource* Sentinel(SceneSourceLink* head) {
    return reinterpret_cast<AnimationSceneSource*>(
        reinterpret_cast<unsigned>(Opaque(head)) - 4u);
}
void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}
}  // namespace

AnimationSceneSource* AnimationSceneSource::Initialize(void* incomingOwner) {
    volatile unsigned word = reinterpret_cast<unsigned>(incomingOwner);
    return InitializeArgument(word);
}
AnimationSceneSource* AnimationSceneSource::InitializeArgument(const volatile unsigned& word) {
    owner = reinterpret_cast<void*>(word);
    table = reinterpret_cast<void**>(NFS_AT(rdata_00893AF4));
    payload = nullptr;
    entries.next = &entries;
    entries.previous = &entries;
    return this;
}

AnimationSceneSourceEntry* AnimationSceneSource::Append(void* source, void* extra) {
    volatile unsigned words[2] = {reinterpret_cast<unsigned>(source), reinterpret_cast<unsigned>(extra)};
    return AppendArguments(words);
}
AnimationSceneSourceEntry* AnimationSceneSource::AppendArguments(const volatile unsigned* words) {
    auto* const source = reinterpret_cast<const volatile unsigned*>(words[0]);
    // Native probes this word before allocating, even if allocation will fail.
    [[maybe_unused]] const unsigned initialKey = *source;
    auto* node = static_cast<AnimationSceneSourceEntry*>(Allocate(0x14));
    if (node != nullptr) {
        const unsigned key = *source;
        void* const extra = reinterpret_cast<void*>(words[1]);
        node->key = key;
        node->source = const_cast<unsigned*>(source);
        node->extra = extra;
    }
    auto* const tail = static_cast<SceneSourceLink*>(entries.previous);
    SceneSourceLink* const head = &entries;
    // Preserve the native null-allocation writes and subsequent fault.
    node = Opaque(node);
    tail->next = node;
    head->previous = node;
    node->link.previous = tail;
    node->link.next = head;
    return node;
}

AnimationSceneSource* AnimationSceneSources::Find(unsigned key) {
    volatile unsigned word = key;
    return FindArgument(word);
}
AnimationSceneSource* AnimationSceneSources::FindArgument(const volatile unsigned& word) {
    SceneSourceLink* const head = Registry();
    AnimationSceneSource* node = SourceFromLink(head->next);
    const unsigned key = word;
    AnimationSceneSource* const sentinel = Sentinel(head);
    while (node != sentinel) {
        AnimationScenePayload* const payload = node->payload;
        if (payload->key == key) return node;
        node = SourceFromLink(node->registryLink.next);
    }
    return nullptr;
}

AnimationSceneSource* AnimationSceneSources::Create(void* owner, void* record) {
    volatile unsigned words[2] = {reinterpret_cast<unsigned>(owner), reinterpret_cast<unsigned>(record)};
    return CreateArguments(words);
}
AnimationSceneSource* AnimationSceneSources::CreateArguments(const volatile unsigned* words) {
    auto* const source = static_cast<AnimationSceneSource*>(Allocate(0x1c));
    if (source == nullptr) return nullptr;
    source->InitializeArgument(words[0]);
    const unsigned record = words[1];
    auto* const payload = reinterpret_cast<AnimationScenePayload*>(record + 8u);
    source->payload = payload;
    payload->data = reinterpret_cast<void*>(reinterpret_cast<unsigned>(payload) + 0x40u);
    SceneSourceLink* const head = Registry();
    auto* const tail = static_cast<SceneSourceLink*>(head->previous);
    SceneSourceLink* const link = &source->registryLink;
    tail->next = link;
    head->previous = link;
    link->previous = tail;
    link->next = head;
    return source;
}

int AnimationSceneSources::Load(void* incomingChunk) {
    auto* const chunk = static_cast<Chunk*>(incomingChunk);
    if (chunk->tag != 0x80037020u) return 0;
    const unsigned length = chunk->length;
    const unsigned begin = reinterpret_cast<unsigned>(chunk) + 8u;
    const unsigned end = begin + length;
    unsigned current = begin;
    AnimationSceneSource* source = nullptr;
    while (current != end) {
        auto* const record = reinterpret_cast<Chunk*>(current);
        const unsigned tag = record->tag;
        if (tag == 0x37030u) {
            source = Create(chunk, record);
        } else if (tag == 0x37040u && source != nullptr) {
            const unsigned size = record->length;
            const unsigned aligned = (current + 0x17u) & ~0xfu;
            const unsigned extra = size - aligned + current + 8u;
            source->Append(reinterpret_cast<void*>(aligned), reinterpret_cast<void*>(extra));
        }
        current += record->length + 8u;
    }
    return 1;
}

int AnimationSceneSources::Unload(void* incomingChunk) {
    auto* const chunk = static_cast<Chunk*>(incomingChunk);
    if (chunk->tag != 0x80037020u) return 0;
    SceneSourceLink* const head = Registry();
    AnimationSceneSource* node = SourceFromLink(head->next);
    AnimationSceneSource* const sentinel = Sentinel(head);
    while (node != sentinel) {
        AnimationSceneSource* const next = SourceFromLink(node->registryLink.next);
        if (node->owner == chunk) {
            auto* const after = static_cast<SceneSourceLink*>(node->registryLink.next);
            auto* const before = static_cast<SceneSourceLink*>(node->registryLink.previous);
            before->next = after;
            after->previous = before;
            void** const table = node->table;
            auto* const destroy = reinterpret_cast<DeleteSource*>(*reinterpret_cast<void* volatile*>(table));
            destroy(node, 1);
            break;
        }
        node = next;
    }
    return 1;
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044c260, nfs::anim::DrainAnimationSceneSourceRegistry);
NFS_DIAGNOSTIC_CODE(0x0044c260, nfs::anim::DrainAnimationSceneSourceRegistry);
NFS_BIND_CODE(0x00884ad0, nfs::anim::InitializeAnimationSceneSourceRegistry);
NFS_DIAGNOSTIC_CODE(0x00884ad0, nfs::anim::InitializeAnimationSceneSourceRegistry);
