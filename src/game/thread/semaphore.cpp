#include "game/thread/semaphore.h"
#include "game/memory/runtime_memory.h"
#include "platform/threads.h"
#include "core/hook.h"

namespace nfs::time { unsigned TickCount(); }

namespace nfs::thread {
namespace {
struct __attribute__((may_alias)) ConstructorArguments {
    const SemaphoreDescription* volatile description;
    volatile int createUnnamed;
};

Semaphore* __attribute__((noipa)) ConstructIncoming(
    Semaphore* self, const ConstructorArguments* incoming) {
    // Native tests the first argument before clearing storage, but rereads it
    // for Open on the explicit-descriptor path. Keep that aliasing boundary.
    const bool noDescription = incoming->description == nullptr;
    self->handle = nullptr;
    self->count = 0;
    alignas(4) unsigned char scratch[0x18];
    const SemaphoreDescription* description;
    if (noDescription && (incoming->createUnnamed & 0xff) != 0) {
        auto* const unnamed = reinterpret_cast<volatile SemaphoreDescription*>(scratch);
        unnamed->initialCount = 0;
        unnamed->name[0] = 0;
        unnamed->options = 1;
        description = const_cast<const SemaphoreDescription*>(unnamed);
    } else {
        description = incoming->description;
    }
    Semaphore::Open(self, description);
    return self;
}

Semaphore* __attribute__((noipa)) DeleteIncoming(
    Semaphore* self, const volatile unsigned* flags) {
    Semaphore::Close(self);
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0)
        memory::runtime::Release(self);
    return self;
}
}  // namespace

Semaphore* NFS_THISCALL Semaphore::Initialize(Semaphore* self) {
    self->handle = nullptr;
    self->count = 0;
    return self;
}

Semaphore* Semaphore::CreateDefault(Semaphore* self) {
    return self == nullptr ? nullptr : Construct(self, nullptr, 1);
}

Semaphore* Semaphore::DestroyOnly(Semaphore* self) {
    return Delete(self, 0u);
}

unsigned Semaphore::DeleteAllocated(Semaphore*) {
    asm volatile("mov 4(%%esp),%%ecx\n\ttest %%ecx,%%ecx\n\tjz 1f\n\t"
                 "push $1\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t1: ret"
                 :: "i"(&Semaphore::Delete) : "memory");
}

bool NFS_THISCALL Semaphore::Open(
    Semaphore* self, const SemaphoreDescription* description) {
    // The descriptor is held across the atomic writes, which may alias the
    // incoming argument cell. Keep its saved value independent of that cell.
    const SemaphoreDescription* held = description;
    asm volatile("" : "+S"(held) : : "memory");
    if (held == nullptr || self->handle != nullptr) return false;
    __atomic_exchange_n(&self->count, held->initialCount, __ATOMIC_SEQ_CST);
    if (__atomic_fetch_add(&self->count, 0, __ATOMIC_SEQ_CST) < 0)
        __atomic_exchange_n(&self->count, 0, __ATOMIC_SEQ_CST);
    const int initial = __atomic_fetch_add(&self->count, 0, __ATOMIC_SEQ_CST);
    asm volatile("" : "+S"(held) : : "memory");
    const char* const name = held->name[0] != 0 ? held->name : nullptr;
    void* const handle = platform::CreateSemaphore(nullptr, initial, 0x3fffffff, name);
    self->handle = handle;
    return handle != nullptr;
}

int NFS_THISCALL Semaphore::WaitUntil(
    Semaphore* self, const volatile unsigned* deadline) {
    unsigned timeout = *deadline;
    if (timeout != 0 && timeout != 0xffffffffu) {
        const unsigned now = time::TickCount();
        const unsigned target = *deadline;
        timeout = target > now ? target - now : 0;
    }
    const unsigned answer = platform::WaitForObject(self->handle, timeout);
    if (answer != 0) return answer == 0x102u ? -2 : -1;
    __atomic_fetch_sub(&self->count, 1, __ATOMIC_SEQ_CST);
    return __atomic_fetch_add(&self->count, 0, __ATOMIC_SEQ_CST);
}

int NFS_THISCALL Semaphore::Release(Semaphore* self, int amount) {
    if (amount <= 0)
        return __atomic_fetch_add(&self->count, 0, __ATOMIC_SEQ_CST);
    __atomic_fetch_add(&self->count, amount, __ATOMIC_SEQ_CST);
    const int observed = __atomic_fetch_add(&self->count, 0, __ATOMIC_SEQ_CST);
    if (platform::ReleaseSemaphore(self->handle, amount, nullptr) != 0) return observed;
    __atomic_fetch_sub(&self->count, amount, __ATOMIC_SEQ_CST);
    return -1;
}

int NFS_THISCALL Semaphore::Close(Semaphore* self) {
    void* const handle = self->handle;
    return handle == nullptr ? 0 : platform::CloseHandle(handle);
}

Semaphore* NFS_THISCALL Semaphore::Construct(
    Semaphore*, const SemaphoreDescription*, int) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&ConstructIncoming) : "memory");
}

Semaphore* NFS_THISCALL Semaphore::Delete(Semaphore*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x00834e05, nfs::thread::Semaphore::Initialize);
NFS_DIAGNOSTIC_CODE(0x00834e05, nfs::thread::Semaphore::Initialize);
NFS_BIND_CODE(0x00834fb4, nfs::thread::Semaphore::CreateDefault);
NFS_DIAGNOSTIC_CODE(0x00834fb4, nfs::thread::Semaphore::CreateDefault);
NFS_BIND_CODE(0x00834df6, nfs::thread::Semaphore::DestroyOnly);
NFS_DIAGNOSTIC_CODE(0x00834df6, nfs::thread::Semaphore::DestroyOnly);
NFS_BIND_CODE(0x00834f1c, nfs::thread::Semaphore::DeleteAllocated);
NFS_DIAGNOSTIC_CODE(0x00834f1c, nfs::thread::Semaphore::DeleteAllocated);
NFS_BIND_CODE(0x00834e12, nfs::thread::Semaphore::Open);
NFS_DIAGNOSTIC_CODE(0x00834e12, nfs::thread::Semaphore::Open);
NFS_BIND_CODE(0x00834e6d, nfs::thread::Semaphore::WaitUntil);
NFS_DIAGNOSTIC_CODE(0x00834e6d, nfs::thread::Semaphore::WaitUntil);
NFS_BIND_CODE(0x00834ec8, nfs::thread::Semaphore::Release);
NFS_DIAGNOSTIC_CODE(0x00834ec8, nfs::thread::Semaphore::Release);
NFS_BIND_CODE(0x00834f2f, nfs::thread::Semaphore::Construct);
NFS_DIAGNOSTIC_CODE(0x00834f2f, nfs::thread::Semaphore::Construct);
NFS_BIND_CODE(0x00834fca, nfs::thread::Semaphore::Delete);
NFS_DIAGNOSTIC_CODE(0x00834fca, nfs::thread::Semaphore::Delete);
NFS_BIND_CODE(0x00834de4, nfs::thread::Semaphore::Close);
NFS_DIAGNOSTIC_CODE(0x00834de4, nfs::thread::Semaphore::Close);
