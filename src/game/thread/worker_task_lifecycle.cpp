#include "game/thread/worker_task.h"
#include "game/thread/current_thread.h"
#include "game/thread/worker_record_pool.h"
#include "game/memory/runtime_memory.h"
#include "platform/threads.h"
#include "core/hook.h"

namespace nfs::time { unsigned TickCount(); }
namespace nfs::thread {
namespace {
struct __attribute__((may_alias)) JoinArguments {
    const volatile unsigned* volatile deadline;
    volatile unsigned resultWord;
};

// The original result word doubles as the sleep interval while startup is pending.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
SleepDuringStartup(JoinArguments* incoming) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile(
        "lea 4(%%esi),%%eax\n\tpush %%eax\n\tmovl $1,4(%%esi)\n\t"
        "call %P[sleep]\n\tadd $4,%%esp"
        : : "S"(incoming), [sleep] "i"(&CurrentThread::Sleep)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Keep the timeout pending before either fresh record or handle load.
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
WaitWithPendingTimeout(WorkerTask* self, unsigned timeout) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile(
        "push %%eax\n\tmov (%%esi),%%eax\n\tpush (%%eax)\n\t"
        "call %P[wait]\n\tadd $8,%%esp"
        : "+a"(timeout)
        : "S"(self), [wait] "i"(&platform::WaitForObject)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return timeout;
}

int __attribute__((noipa)) JoinIncoming(WorkerTask* self, JoinArguments* incoming) {
    WorkerTaskRecord* const initialRecord = self->record;
    const volatile unsigned* deadline = incoming->deadline;
    asm volatile("" : "+r"(deadline) : : "memory");
    if (initialRecord == nullptr) {
        for (;;) {
            WorkerTaskRecord* const current = self->record;
            if (current != nullptr && current->handle != nullptr) break;
            if (time::TickCount() >= *deadline) break;
            SleepDuringStartup(incoming);
        }
        if (self->record == nullptr) return 0;
        incoming->resultWord = 0;
    }
    if (self->record->handle != nullptr) {
        unsigned timeout = *deadline;
        if (timeout != 0xffffffffu && timeout != 0) {
            const unsigned now = time::TickCount();
            const unsigned target = *deadline;
            timeout = target > now ? target - now : 0;
        }
        if (WaitWithPendingTimeout(self, timeout) == 0x102u)
            return 1;
        platform::CloseHandle(self->record->handle);
        self->record->handle = nullptr;
        self->record->state = WorkerTaskState::Finished;
    }
    auto* const result = reinterpret_cast<unsigned*>(incoming->resultWord);
    if (result != nullptr) *result = self->record->result;
    return 2;
}

int __attribute__((noipa)) PollIncoming(WorkerTask* self,
    unsigned* const volatile* incomingResult) {
    WorkerTaskRecord* const current = self->record;
    if (current == nullptr) return 0;
    if (current->handle != nullptr) {
        unsigned exitCode;
        if (platform::ThreadExitCode(current->handle, &exitCode) != 0) {
            if (exitCode == 0x103u) return 1;
            platform::CloseHandle(self->record->handle);
            self->record->handle = nullptr;
        }
    }
    unsigned* const result = *incomingResult;
    if (result != nullptr) *result = self->record->result;
    self->record->state = WorkerTaskState::Finished;
    return 2;
}

WorkerTask* __attribute__((noipa)) DeleteIncoming(WorkerTask* self,
    const volatile unsigned char* flags) {
    WorkerTask::Destroy(self);
    if ((*flags & 1u) != 0) memory::runtime::Release(self);
    return self;
}
}  // namespace

WorkerTask* NFS_THISCALL WorkerTask::Initialize(WorkerTask* self) {
    self->record = nullptr;
    return self;
}

WorkerTask* WorkerTask::InitializeInPlace(WorkerTask* self) {
    return self == nullptr ? nullptr : Initialize(self);
}

WorkerTaskOptions* NFS_THISCALL WorkerTaskOptions::Initialize(WorkerTaskOptions* self) {
    // The initializer witnesses these fields only; trailing storage is untouched.
    self->unk_0c = -1;
    self->unk_00 = 0;
    self->stackSize = 0;
    self->priority = 0x7f;
    self->unk_10 = 0;
    return self;
}

void* NFS_THISCALL WorkerTask::Handle(WorkerTask* self) {
    WorkerTaskRecord* const current = self->record;
    return current != nullptr ? current->handle : nullptr;
}

int NFS_THISCALL WorkerTask::Priority(WorkerTask* self) {
    WorkerTaskRecord* const current = self->record;
    if (current == nullptr) return -1;
    const unsigned value = static_cast<unsigned>(platform::ThreadPriority(current->handle));
    return __builtin_bit_cast(int, value + 0x7fu);
}

unsigned NFS_THISCALL WorkerTask::SetPriority(WorkerTask* self, int level) {
    WorkerTaskRecord* const current = self->record;
    if (current == nullptr) return 0u;
    const int priority = __builtin_bit_cast(int, static_cast<unsigned>(level) - 0x7fu);
    return platform::SetThreadPriority(current->handle, priority) != 0 ? 1u : 0u;
}

void NFS_STDCALL WorkerTask::OnWake(unsigned long) {}

unsigned NFS_THISCALL WorkerTask::Wake(WorkerTask* self) {
    WorkerTaskRecord* const current = self->record;
    if (current == nullptr) return 0;
    void* const handle = current->handle;
    if (handle == nullptr) return 0;
    return platform::QueueThreadCallback(reinterpret_cast<unsigned>(&OnWake), handle, 0);
}

void NFS_THISCALL WorkerTask::Destroy(WorkerTask* self) {
    WorkerTaskRecord* const current = self->record;
    if (current != nullptr) WorkerRecordPool::Release(current);
}

WorkerTask* WorkerTask::DestroyOnly(WorkerTask* self) { return Delete(self, 0); }
void WorkerTask::Release(WorkerTask* self) { if (self != nullptr) Delete(self, 1); }

int NFS_THISCALL WorkerTask::Join(WorkerTask*, const unsigned*, unsigned*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&JoinIncoming) : "memory");
}
int NFS_THISCALL WorkerTask::Poll(WorkerTask*, unsigned*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&PollIncoming) : "memory");
}
WorkerTask* NFS_THISCALL WorkerTask::Delete(WorkerTask*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x0083536a, nfs::thread::WorkerTask::Initialize);
NFS_DIAGNOSTIC_CODE(0x0083536a, nfs::thread::WorkerTask::Initialize);
NFS_BIND_CODE(0x008354dc, nfs::thread::WorkerTask::InitializeInPlace);
NFS_DIAGNOSTIC_CODE(0x008354dc, nfs::thread::WorkerTask::InitializeInPlace);
NFS_BIND_CODE(0x00835352, nfs::thread::WorkerTaskOptions::Initialize);
NFS_DIAGNOSTIC_CODE(0x00835352, nfs::thread::WorkerTaskOptions::Initialize);
NFS_BIND_CODE(0x00835370, nfs::thread::WorkerTask::Join);
NFS_DIAGNOSTIC_CODE(0x00835370, nfs::thread::WorkerTask::Join);
NFS_BIND_CODE(0x0083541c, nfs::thread::WorkerTask::Poll);
NFS_DIAGNOSTIC_CODE(0x0083541c, nfs::thread::WorkerTask::Poll);
NFS_BIND_CODE(0x0083547a, nfs::thread::WorkerTask::Handle);
NFS_DIAGNOSTIC_CODE(0x0083547a, nfs::thread::WorkerTask::Handle);
NFS_BIND_CODE(0x00835486, nfs::thread::WorkerTask::Priority);
NFS_DIAGNOSTIC_CODE(0x00835486, nfs::thread::WorkerTask::Priority);
NFS_BIND_CODE(0x0083549c, nfs::thread::WorkerTask::SetPriority);
NFS_DIAGNOSTIC_CODE(0x0083549c, nfs::thread::WorkerTask::SetPriority);
NFS_BIND_CODE(0x008354c2, nfs::thread::WorkerTask::OnWake);
NFS_DIAGNOSTIC_CODE(0x008354c2, nfs::thread::WorkerTask::OnWake);
NFS_BIND_CODE(0x00835597, nfs::thread::WorkerTask::Wake);
NFS_DIAGNOSTIC_CODE(0x00835597, nfs::thread::WorkerTask::Wake);
NFS_BIND_CODE(0x00835664, nfs::thread::WorkerTask::Destroy);
NFS_DIAGNOSTIC_CODE(0x00835664, nfs::thread::WorkerTask::Destroy);
NFS_BIND_CODE(0x008358e3, nfs::thread::WorkerTask::Delete);
NFS_DIAGNOSTIC_CODE(0x008358e3, nfs::thread::WorkerTask::Delete);
NFS_BIND_CODE(0x00835895, nfs::thread::WorkerTask::DestroyOnly);
NFS_DIAGNOSTIC_CODE(0x00835895, nfs::thread::WorkerTask::DestroyOnly);
NFS_BIND_CODE(0x008358a4, nfs::thread::WorkerTask::Release);
NFS_DIAGNOSTIC_CODE(0x008358a4, nfs::thread::WorkerTask::Release);
