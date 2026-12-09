#include "game/sim/tasks/simtask.h"
#include "game/sim/tasks/task_queue.h"

#include "core/hook.h"
#include "core/opaque.h"

#include <new>

namespace nfs::sim {
namespace {
void StoreLevel(float& destination, unsigned bits) {
    asm volatile("flds %1\n\tfstps %0" : "=m"(destination) : "m"(bits)
                 : "st", "memory");
}

void StorePriorityAndProgress(SimTask& task, unsigned priority, unsigned rateBits) {
    asm volatile("flds %2\n\tmovl %3,%0\n\tfchs\n\tfstps %1"
                 : "=m"(task.priority), "=m"(task.progress)
                 : "m"(rateBits), "r"(priority) : "st", "memory");
}

void* NFS_THISCALL ConstructEntry(void* storage, unsigned priority, unsigned levelBits,
                                unsigned receiverWord, unsigned rateBits, unsigned flags) {
    return SimTask::ConstructEncoded(storage, priority, levelBits, receiverWord, rateBits, flags);
}
}

namespace detail {
__attribute__((noipa)) unsigned short CompareTaskFloat(unsigned bits, const float& bound) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(bits), "m"(bound) : "st", "memory");
    return status;
}
}

SimTask* SimTask::ConstructEncoded(void* storage, unsigned priority, unsigned levelBits,
                                   unsigned receiverWord, unsigned rateBits, unsigned flags) {
    auto* const task = ::new (storage) SimTask;
    const unsigned short status = TaskQueue::CompareLevelAndCount(levelBits);
    const unsigned selectedLevel = (status & 0x0500u) == 0x0100u ? levelBits : 0x3f800000u;
    StoreLevel(task->period, selectedLevel);
    StorePriorityAndProgress(*task, priority, rateBits);
    Opaque(task)->receiver = reinterpret_cast<void*>(receiverWord);
    Opaque(task)->flags = flags & 0xfu;
    Opaque(task)->previous = nullptr;
    Opaque(task)->next = nullptr;
    // Raw zero publication, without another x87 consumption.
    __builtin_memset(&Opaque(task)->accumulated, 0, sizeof(task->accumulated));
    TaskQueue::AssignIdentifier(task);
    Opaque(task)->unk_24 = 0;
    TaskQueue::Link(task);
    return task;
}

// Legacy caller 6ed0f0 still carries ECX through the constructor. Copy the five
// raw stack words without loading either float; the C++ body returns self.
__attribute__((naked)) void* NFS_THISCALL SimTask_SimTask(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned priority,
    [[maybe_unused]] float level, [[maybe_unused]] unsigned receiverWord,
    [[maybe_unused]] float rate, [[maybe_unused]] unsigned flags) {
    asm volatile("push %%ecx\n\t"
                 "push 0x18(%%esp)\n\tpush 0x18(%%esp)\n\tpush 0x18(%%esp)\n\t"
                 "push 0x18(%%esp)\n\tpush 0x18(%%esp)\n\tcall %P0\n\t"
                 "pop %%ecx\n\tret $0x14" : : "i"(&ConstructEntry));
    __builtin_unreachable();
}
}

NFS_BIND_CODE(0x006eccd0, nfs::sim::SimTask_SimTask);
NFS_DIAGNOSTIC_CODE(0x006eccd0, nfs::sim::SimTask_SimTask);
