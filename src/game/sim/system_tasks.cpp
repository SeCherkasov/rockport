#include "game/sim/system.h"
#include "game/sim/tasks/task_queue.h"
#include <cstdint>
#if !defined(__x86_64__)
#include "game/sim/original_data/objects.h"
#endif
namespace nfs::sim {
unsigned char SimSystem::OnTask(void* which, void* subject) {
    return OnTaskArgument(which, subject);
}
unsigned char SimSystem::OnTaskArgument(void* which, void* const volatile& subject) {
    // Borrow the caller cell until the selected stage reaches its native read.
    // The identifiers are read in native dispatch order, after each prior test.
    if (which == reinterpret_cast<void*>(dynamicsTask)) {
        ExecuteDynamics(subject);
        return 1;
    }
    if (which == reinterpret_cast<void*>(worldTask)) {
        ExecuteWorld(static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(subject)));
        return 1;
    }
    if (which == reinterpret_cast<void*>(modelTask)) {
        ExecuteModels(static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(subject)));
        return 1;
    }
    if (which == reinterpret_cast<void*>(dynamicsFinishTask)) {
        FinishDynamics();
        return 1;
    }
    return 0;
}
void SimSystem::RunAllTasks(unsigned carriedBits) {
    const unsigned amountBits = stepBits;
#if defined(__x86_64__)
    services->runTasks(amountBits, carriedBits);
#else
    TaskQueue::RunAllEncoded(amountBits, carriedBits);
#endif
}
}
