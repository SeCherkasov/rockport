#include "game/sim/tasks/simtask.h"
#include "game/sim/tasks/task_queue.h"
#include "game/sim/tasks/callback_capture.h"
#include "game/sim/system_publication.h"

#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

SimTask* volatile& TaskQueue::Head() {
    return SimTaskQueueHead();
}
SimTask* TaskQueue::First() { return Head(); }

unsigned TaskQueue::Count() {
    return SimTaskQueueCount();
}

unsigned short TaskQueue::CompareLevelAndCount(unsigned bits) {
    unsigned short status;
    const float& one = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    auto& count = SimTaskQueueCount();
    // 6eccd0 publishes count between FCOMP and FNSTSW, before task fields.
    asm volatile("flds %2\n\tmovl %1,%%eax\n\tfcomps %3\n\tincl %%eax\n\t"
                 "movl %%eax,%1\n\tfnstsw %%ax"
                 : "=&a"(status), "+m"(count) : "m"(bits), "m"(one)
                 : "st", "cc", "memory");
    return status;
}

void TaskQueue::AssignIdentifier(SimTask* task) {
    auto& next = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_00901AE0));
    static_cast<volatile SimTask*>(task)->identifier = next;
    // Keep the second counter read after publishing the task's identifier.
    next = next + 1u;
}

void TaskQueue::Link(SimTask* task) {
    SimTask* current = First();
    if (current == nullptr) {
        Head() = task;
        return;
    }
    const unsigned ownPriority = static_cast<volatile SimTask*>(task)->priority;
    while (static_cast<volatile SimTask*>(current)->priority <= ownPriority) {
        SimTask* const following = static_cast<volatile SimTask*>(current)->next;
        if (following == nullptr) {
            static_cast<volatile SimTask*>(task)->previous = current;
            static_cast<volatile SimTask*>(current)->next = task;
            return;
        }
        current = following;
    }
    auto* const fields = static_cast<volatile SimTask*>(task);
    fields->next = current;
    fields->previous = static_cast<volatile SimTask*>(current)->previous;
    if (current == First()) Head() = task;
    SimTask* const before = fields->previous;
    if (before != nullptr) static_cast<volatile SimTask*>(before)->next = task;
    SimTask* const after = fields->next;
    if (after != nullptr) static_cast<volatile SimTask*>(after)->previous = task;
}

void TaskQueue::RunAllEncoded(unsigned amountBits, unsigned weightBits) {
    RunFromEncoded(First(), amountBits, weightBits);
}

void TaskQueue::RunFromEncoded(SimTask* task, unsigned amountBits, unsigned weightBits) {
    if (callback_capture::Enabled()) {
        struct Invocation { SimTask* task; unsigned amount; unsigned weight; } call{task, amountBits, weightBits};
        callback_capture::RunBatch([](void* payload) {
            auto& call = *static_cast<Invocation*>(payload);
            SimTask* task = call.task;
            while (task != nullptr) {
                task->RunEncoded(call.amount, call.weight);
                task = static_cast<volatile SimTask*>(task)->next;
            }
        }, &call);
        return;
    }
    while (task != nullptr) {
        task->RunEncoded(amountBits, weightBits);
        // 6ece7e follows the live link after the callback has run.
        task = static_cast<volatile SimTask*>(task)->next;
    }
}

void TaskQueue::Unlink(SimTask* task) {
    unsigned registers[3] = {};
    UnlinkRegisters(task, registers);
}

void TaskQueue::UnlinkRegisters(SimTask* task, unsigned* registers) {
    registers[1] = reinterpret_cast<unsigned>(task);
    auto* const fields = static_cast<volatile SimTask*>(task);
    auto& head = Head();
    if (head == task) head = fields->next;
    SimTask* const before = fields->previous;
    if (before != nullptr) {
        SimTask* const next = fields->next;
        registers[2] = reinterpret_cast<unsigned>(next);
        static_cast<volatile SimTask*>(before)->next = next;
    }
    // The first store may alias this task. Native reloads the next link.
    SimTask* const after = fields->next;
    registers[0] = reinterpret_cast<unsigned>(after);
    if (after != nullptr) {
        SimTask* const previous = fields->previous;
        registers[1] = reinterpret_cast<unsigned>(previous);
        static_cast<volatile SimTask*>(after)->previous = previous;
    }
    auto& count = SimTaskQueueCount();
    count = count - 1u;
}

void TaskQueue::Release(SimTask* task) {
    Unlink(task);
    memory::FastMemFree(memory::kFastMem, task, sizeof(SimTask), nullptr);
}

void TaskQueue::Shutdown() {
    SimTask* task = First();
    while (task != nullptr) {
        // 6f4390 snapshots the link before unlinking or returning storage.
        SimTask* const next = static_cast<volatile SimTask*>(task)->next;
        Release(task);
        task = next;
    }
}

void TaskQueue::Collect() {
    SimTask* task = First();
    while (task != nullptr) {
        const auto* const fields = static_cast<const volatile SimTask*>(task);
        const unsigned flags = fields->flags;
        // Native reads flags before next, and next before the optional release.
        SimTask* const next = fields->next;
        if ((flags & 0x10u) != 0) Release(task);
        task = next;
    }
}
}
