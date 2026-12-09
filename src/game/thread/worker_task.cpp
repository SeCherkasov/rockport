#include "game/thread/thread_handle_registry.h"
#include "game/thread/worker_task.h"
#include "game/thread/worker_record_pool.h"
#include "platform/threads.h"
#include "core/hook.h"

namespace nfs::thread {
// The thread-runtime boundary retains its owner.
unsigned StartThread_85d600(void* attributes, unsigned stackSize, void* start,
    void* argument, unsigned flags, unsigned* threadId);

namespace {
struct __attribute__((may_alias)) StartArguments {
    void* volatile target;
    unsigned volatile argument;
    const WorkerTaskOptions* volatile options;
};
static_assert(sizeof(StartArguments) == 12);
static_assert(offsetof(StartArguments, options) == 8);

// Keep the first publication packet through the function call and final publish.
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
ExecuteFunction(WorkerTaskRecord* record) {
    const unsigned argument = record->argument;
    WorkerFunction* const function = record->target.function;
    unsigned result;
    // An actual frame anchor is required for every manually pending packet.
    asm volatile("" : : "m"(*static_cast<volatile unsigned*>(
        __builtin_frame_address(0))) : "memory");
    asm volatile(
        "push $0\n\tpush 20(%%esi)\n\tcall %P[publish]\n\t"
        "push %%ebx\n\tmovl $1,4(%%esi)\n\tcall *%%edi\n\t"
        "mov %%eax,%%edi\n\tpush $0\n\tpush $0\n\t"
        "mov %%edi,8(%%esi)\n\tcall %P[publish]\n\tadd $20,%%esp\n\t"
        "mov %%esi,%%ecx\n\tmovl $2,4(%%esi)\n\tcall %P[release]"
        : "=D"(result)
        : "0"(function), "S"(record), "b"(argument),
          [publish] "i"(&ThreadHandleRegistry::Publish), [release] "i"(&WorkerRecordPool::Release)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
ExecuteObject(WorkerTaskRecord* record) {
    const unsigned argument = record->argument;
    WorkerObject* const object = record->target.object;
    unsigned result;
    asm volatile("" : : "m"(*static_cast<volatile unsigned*>(
        __builtin_frame_address(0))) : "memory");
    asm volatile(
        "push $0\n\tpush 20(%%esi)\n\tcall %P[publish]\n\t"
        "pop %%ecx\n\tpop %%ecx\n\tmovl $1,4(%%esi)\n\t"
        "mov (%%edi),%%eax\n\tpush %%ebx\n\tmov %%edi,%%ecx\n\tcall *(%%eax)\n\t"
        "mov %%eax,%%edi\n\tpush $0\n\tpush $0\n\t"
        "mov %%edi,8(%%esi)\n\tcall %P[publish]\n\tpop %%ecx\n\tpop %%ecx\n\t"
        "mov %%esi,%%ecx\n\tmovl $2,4(%%esi)\n\tcall %P[release]"
        : "=D"(result)
        : "0"(object), "S"(record), "b"(argument),
          [publish] "i"(&ThreadHandleRegistry::Publish), [release] "i"(&WorkerRecordPool::Release)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

struct StartedRecord {
    unsigned handle;
    WorkerTaskRecord* record;
};

// The six starter words remain pending through the fresh record write and read.
template <auto entry>
StartedRecord __attribute__((noipa, optimize("no-omit-frame-pointer")))
Begin(WorkerTask* self, unsigned stackSize) {
    unsigned threadId;
    unsigned handle;
    WorkerTaskRecord* record;
    asm volatile("" : : "m"(*static_cast<volatile unsigned*>(
        __builtin_frame_address(0))) : "memory");
    asm volatile(
        "push %%edi\n\tpush $4\n\tpush (%%esi)\n\tpush $%c[entry]\n\t"
        "push %%ebx\n\tpush $0\n\tcall %P[start]\n\t"
        "mov (%%esi),%%ecx\n\tmov %%eax,(%%ecx)\n\t"
        "mov (%%esi),%%ecx\n\tmov (%%ecx),%%eax\n\tadd $24,%%esp"
        : "=a"(handle), "=c"(record)
        : "S"(self), "b"(stackSize), "D"(&threadId),
          [entry] "i"(entry), [start] "i"(&StartThread_85d600)
        : "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return {handle, record};
}

template <bool objectMode>
void* __attribute__((noipa)) StartIncoming(WorkerTask* self,
    StartArguments* incoming) {
    WorkerTaskRecord* const previous = self->record;
    if (previous != nullptr) {
        WorkerRecordPool::Release(previous);
    }

    auto* const claimed = WorkerRecordPool::Acquire();
    if (claimed != nullptr) WorkerRecordPool::Initialize(claimed);
    self->record = claimed;
    // Native deliberately proceeds through the null-claim path without a guard.
    WorkerRecordPool::AddReference(claimed);
    WorkerRecordPool::AddReference(self->record);

    WorkerTaskRecord* const targetRecord = self->record;
    void* const target = incoming->target;
    const WorkerTaskOptions* const options = incoming->options;
    if constexpr (objectMode) {
        targetRecord->target.object = static_cast<WorkerObject*>(target);
    } else {
        targetRecord->target.function = reinterpret_cast<WorkerFunction*>(target);
    }
    WorkerTaskRecord* const argumentRecord = self->record;
    argumentRecord->argument = incoming->argument;
    const unsigned stackSize = options != nullptr ? options->stackSize : 0u;

    StartedRecord started;
    if constexpr (objectMode) {
        started = Begin<&WorkerTask::RunObject>(self, stackSize);
    } else {
        started = Begin<&WorkerTask::RunFunction>(self, stackSize);
    }
    if (started.handle == 0u) {
        WorkerRecordPool::Release(started.record);
        WorkerRecordPool::Release(self->record);
        self->record = nullptr;
        return nullptr;
    }

    started.record->context = reinterpret_cast<void*>(started.handle);
    if (options != nullptr) {
        const int priority = options->priority;
        if (priority != 0x7f) {
            WorkerTask::SetPriority(self, priority);
        }
    }
    ::nfs::platform::ResumeThread(self->record->handle);
    return self->record->handle;
}
}  // namespace

void* NFS_THISCALL WorkerTask::StartFunction(WorkerTask*, WorkerFunction*,
    void*, const WorkerTaskOptions*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : [body] "i"(&StartIncoming<false>) : "memory");
}

void* NFS_THISCALL WorkerTask::StartObject(WorkerTask*, WorkerObject*,
    unsigned, const WorkerTaskOptions*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : [body] "i"(&StartIncoming<true>) : "memory");
}

unsigned NFS_STDCALL WorkerTask::RunFunction(WorkerTaskRecord* record) {
    return ExecuteFunction(record);
}

unsigned NFS_STDCALL WorkerTask::RunObject(WorkerTaskRecord* record) {
    return ExecuteObject(record);
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x00835670, nfs::thread::WorkerTask::RunFunction);
NFS_DIAGNOSTIC_CODE(0x00835670, nfs::thread::WorkerTask::RunFunction);
NFS_BIND_CODE(0x008356bb, nfs::thread::WorkerTask::StartFunction);
NFS_DIAGNOSTIC_CODE(0x008356bb, nfs::thread::WorkerTask::StartFunction);
NFS_BIND_CODE(0x00835780, nfs::thread::WorkerTask::RunObject);
NFS_DIAGNOSTIC_CODE(0x00835780, nfs::thread::WorkerTask::RunObject);
NFS_BIND_CODE(0x008357d0, nfs::thread::WorkerTask::StartObject);
NFS_DIAGNOSTIC_CODE(0x008357d0, nfs::thread::WorkerTask::StartObject);
