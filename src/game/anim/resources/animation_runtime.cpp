#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/resources/animation_runtime.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "game/anim/resources/symbol_registries.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using InitializeManager = void NFS_THISCALL(void*, unsigned);
using ShutdownManager = void NFS_THISCALL(void*);
using DeleteManager = void NFS_THISCALL(void*, int);
using AllocateWorkspace = void*(unsigned, unsigned);
using ReleaseWorkspace = void(void*, unsigned);

struct __attribute__((may_alias)) ManagerOperations {
    DeleteManager* destroy;
    InitializeManager* initialize;
    ShutdownManager* shutdown;
};
struct __attribute__((may_alias)) Manager {
    ManagerOperations* volatile operations;
};
static_assert(offsetof(ManagerOperations, initialize) == 4);
static_assert(offsetof(ManagerOperations, shutdown) == 8);

Manager* CurrentManager() {
    return static_cast<Manager*>(::nfs::anim::ReadCurrentAnimationChannelManagerVolatile());
}
const char* ObjectSymbolName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_00895478));
}
void Release(void* memory, unsigned bytes) {
    auto* const release = ::nfs::anim::ReadAnimationReleaser<ReleaseWorkspace, true>();
    release(memory, bytes);
}
}  // namespace

void AnimationRuntime::Initialize(unsigned capacity) {
    volatile unsigned word = capacity;
    InitializeArgument(word);
}
void AnimationRuntime::InitializeArgument(const volatile unsigned& capacity) {
    CodeAt<void()>(0x0048d540u)();
    Manager* const manager = CurrentManager();
    const unsigned requested = capacity;
    ManagerOperations* const operations = manager->operations;
    operations->initialize(manager, requested);
    auto* const allocate = ::nfs::anim::ReadAnimationAllocator<AllocateWorkspace, true>();
    void* const token = allocate(1u, 0u);
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_009117EC)) = token;
    AnimationSymbolTables::ObjectRegistry().first.Add(ObjectSymbolName(), CodeAddress<unsigned>(0x0048e3e0u));
    AnimationSymbolTables::ObjectRegistry().second.Add(ObjectSymbolName(), CodeAddress<unsigned>(0x0048e410u));
}
void AnimationRuntime::Shutdown() {
    AnimationSymbolTables::ObjectRegistry().first.Remove(ObjectSymbolName());
    AnimationSymbolTables::ObjectRegistry().second.Remove(ObjectSymbolName());
    auto& buffers = AnimationScratchBuffers();
    unsigned cursor = Opaque(reinterpret_cast<unsigned>(buffers));
    const unsigned end = Opaque(reinterpret_cast<unsigned>(buffers + kAnimationScratchBufferCount));
    do {
        auto* const scratch = reinterpret_cast<const volatile AnimationScratchBuffer*>(cursor);
        void* const memory = scratch->memory;
        if (memory != nullptr) {
            const unsigned bytes = scratch->bytes;
            Release(memory, bytes);
        }
        cursor += sizeof(AnimationScratchBuffer);
    } while (static_cast<int>(cursor) < static_cast<int>(end));
    void* const token = *reinterpret_cast<void* volatile*>(NFS_AT(bss_009117EC));
    if (token != nullptr) Release(token, 1u);
    Manager* const manager = CurrentManager();
    ManagerOperations* const operations = manager->operations;
    operations->shutdown(manager);
    Manager* const owner = static_cast<Manager*>(::nfs::anim::ReadOwnedAnimationChannelManagerVolatile());
    if (owner != nullptr) {
        ManagerOperations* const ownedOperations = owner->operations;
        ownedOperations->destroy(owner, 1);
    }
}
}  // namespace nfs::anim
