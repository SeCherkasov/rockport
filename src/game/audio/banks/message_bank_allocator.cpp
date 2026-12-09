#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_allocator_tables.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::audio {
int WaitRegistryMutex();
int ReleaseRegistryMutex();
namespace {
using AllocateMethod = void* NFS_THISCALL(void*, unsigned, const char*, int);
using FreeNode = void NFS_THISCALL(void*, void*, int);
using DestroyNode = void NFS_THISCALL(void*, int);
struct __attribute__((may_alias)) ObjectPrefix { void* volatile* volatile methods; };
typedef void* Pointer __attribute__((may_alias));
void* CurrentAllocator() {
    return *reinterpret_cast<volatile Pointer*>(NFS_AT(bss_009C29D8));
}
template<class Fn> Fn* Method(void* object, unsigned index) {
    return reinterpret_cast<Fn*>(static_cast<volatile ObjectPrefix*>(object)->methods[index]);
}
const char* AllocationNote() { return AllocatorTables().note; }
static_assert(sizeof(ObjectPrefix) == 4 && offsetof(ObjectPrefix, methods) == 0);
} // namespace

void* MessageBankRuntime::AllocateNode(unsigned bytes) {
    void* const allocator = CurrentAllocator();
    return Method<AllocateMethod>(allocator, 1)(allocator, bytes, AllocationNote(), 1);
}
int NFS_THISCALL MessageBankRuntime::ReleaseNode(void* block) {
    Method<DestroyNode>(block, 4)(block, 0);
    void* const allocator = CurrentAllocator();
    Method<FreeNode>(allocator, 2)(allocator, block, 0);
    return 0;
}
void* MessageBankRuntime::CreateSecondary(void* allocator) {
    void* const block = Method<AllocateMethod>(allocator, 1)(allocator, 4, AllocationNote(), 1);
    if (block != nullptr) {
        *static_cast<volatile Pointer*>(block) = const_cast<NfsCodePtr*>(AllocatorTables().secondary);
    }
    return block;
}
__attribute__((noipa)) void* MessageBankRuntime::AllocateNodeIncoming(volatile Word* input) {
    WaitRegistryMutex();
    void* const block = AllocateNode(input[0]);
    ReleaseRegistryMutex();
    return block;
}
} // namespace nfs::audio
