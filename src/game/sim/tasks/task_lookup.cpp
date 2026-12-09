#include "game/sim/tasks/simtask.h"
#include "game/sim/tasks/task_queue.h"

#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));

SimTask* FindFrom(SimTask* task, unsigned identifier) {
    while (task != nullptr) {
        const auto* const fields = static_cast<const volatile SimTask*>(task);
        if (fields->identifier == identifier) break;
        task = fields->next;
    }
    return task;
}
}  // namespace

SimTask* TaskQueue::FindToken(unsigned identifier) {
    return FindFrom(First(), identifier);
}

void TaskQueue::CancelToken(unsigned identifier) {
    auto* const task = static_cast<volatile SimTask*>(Opaque(FindToken(identifier)));
    // A missing token retains the original failed lookup's flags access.
    task->flags = task->flags | 0x10u;
}

SimTask* TaskQueue::SetPeriodEncoded(unsigned identifier, unsigned periodBits) {
    unsigned registers[2] = {};
    return SetPeriodArguments(identifier, periodBits, registers);
}

SimTask* TaskQueue::SetPeriodArguments(const unsigned& identifier,
                                    const unsigned& periodBits, unsigned* registers) {
    SimTask* task = First();
    if (task != nullptr) {
        const unsigned key = static_cast<const volatile unsigned&>(identifier);
        registers[0] = key;
        task = FindFrom(task, key);
    }
    // The rate remains an encoded word: assigning through float would add
    // an x87 conversion, including for signaling NaNs in the stored payload.
    const unsigned bits = static_cast<const volatile unsigned&>(periodBits);
    if (task != nullptr) registers[0] = bits;
    else registers[1] = bits;
    *Opaque(reinterpret_cast<volatile Word*>(task)) = bits;
    return task;
}

struct TaskLookupEntry {
    static SimTask* SetPeriod(const unsigned& identifier, const unsigned& periodBits,
                              unsigned* registers) {
        return TaskQueue::SetPeriodArguments(identifier, periodBits, registers);
    }
};

// Both native copies ignore incoming ECX and consume two physical words.
__attribute__((naked)) SimTask* NFS_STDCALL SetTaskPeriod(unsigned, unsigned) {
    asm volatile("sub $8,%%esp\n\tmov %%ecx,(%%esp)\n\tmov %%edx,4(%%esp)\n\t"
                 "mov %%esp,%%eax\n\tlea 12(%%esp),%%edx\n\tpush %%eax\n\t"
                 "lea 4(%%edx),%%eax\n\tpush %%eax\n\tpush %%edx\n\t"
                 "call %P0\n\tlea 12(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret $8"
                 :: "i"(&TaskLookupEntry::SetPeriod));
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006e8b60, nfs::sim::SetTaskPeriod);
NFS_DIAGNOSTIC_CODE(0x006e8b60, nfs::sim::SetTaskPeriod);
NFS_BIND_CODE(0x006e9c60, nfs::sim::SetTaskPeriod);
NFS_DIAGNOSTIC_CODE(0x006e9c60, nfs::sim::SetTaskPeriod);
