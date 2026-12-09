#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/skeleton/skeleton.h"
#include "game/anim/resources/dynamic_loader.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {

CAnimSkeleton* CAnimSkeleton::Initialize() {
    resolved = 0;
    name = nullptr;
    nameHash = 0;
    chunk = nullptr;
    loadRequested = 0;
    loader = nullptr;
    asset = nullptr;
    return this;
}
int CAnimSkeleton::LoadPayload(void* payload, unsigned size) {
    volatile unsigned words[2] = {reinterpret_cast<unsigned>(payload), size};
    return LoadPayloadArguments(words);
}
int CAnimSkeleton::LoadPayloadArguments(const volatile unsigned* words) {
    const unsigned payload = words[0];
    if (payload == 0) return 0;
    using Allocate = void*(unsigned, unsigned);
    void* const allocation = (::nfs::anim::ReadAnimationAllocator<Allocate, true>())(0x30u, 0u);
    // The size is captured after allocation, before calling the loader ctor.
    const unsigned size = words[1];
    void* const created = allocation != nullptr
        ? static_cast<DynamicAnimationLoader*>(allocation)->Initialize(payload, size, 0u) : nullptr;
    loader = created;
    payloadSize = size;
    loadRequested = 1;
    Resolve();
    return 0;
}
void CAnimSkeleton::Resolve() {
    void* const captured = loader;
    if (captured == nullptr) return;
    int cursor = 0;
    unsigned result[4];
    result[0] = 0;
    result[2] = 0;
    if (!static_cast<DynamicAnimationLoader*>(captured)->FindNextSymbol(
            reinterpret_cast<const char*>(NFS_AT(rdata_00895490)), &cursor, result)) {
        asset = nullptr;
        return;
    }
    const char* const foundName = reinterpret_cast<const char*>(result[0]);
    void* const foundAsset = reinterpret_cast<void*>(result[2]);
    name = foundName;
    nameHash = str::Hash(foundName);
    asset = foundAsset;
    resolved = foundAsset != nullptr ? 1u : 0u;
}
void CAnimSkeleton::Cleanup() {
    void* const held = loader;
    resolved = 0;
    name = nullptr;
    nameHash = 0;
    loadRequested = 0;
    if (held != nullptr) {
        static_cast<DynamicAnimationLoader*>(held)->Cleanup();
        using Free = void(void*, unsigned);
        (::nfs::anim::ReadAnimationReleaser<Free, true>())(held, 0x30u);
        loader = nullptr;
    }
    asset = nullptr;
}
CAnimSkeleton* CAnimSkeleton::Delete(unsigned flags) {
    volatile unsigned word = flags;
    return DeleteArgument(word);
}
CAnimSkeleton* CAnimSkeleton::DeleteArgument(const volatile unsigned& word) {
    const unsigned char flags = *reinterpret_cast<const volatile unsigned char*>(&word);
    if ((flags & 1u) != 0) SkeletonRegistry::Release(this);
    return this;
}
}  // namespace nfs::anim
