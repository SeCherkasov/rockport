#include "game/sim/schedule.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/init/original_data/objects.h"

#include <new>

namespace nfs::sim {

Schedule* Schedule::Construct(void* storage, int count) {
    auto* const schedule = ::new (storage) Schedule;
    schedule->listCount = count;
    schedule->vtable = NFS_AT(rdata_008A7F30);
    schedule->nextSerial = 1000;
    for (ScheduleList*& list : schedule->lists) list = nullptr;

    struct Construction {
        Schedule* schedule;
        ScheduleList* volatile list = nullptr;
        volatile bool cleanup = false;
    } construction{schedule};
    // EH879e3f/map8dd0ec has one state: free the current raw12-byte
    // head. Completed lists are not unwound if a later allocation fails.
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<Construction*>(payload);
            unsigned index = 0;
            int limit = state.schedule->listCount;
            while (static_cast<int>(index) < limit) {
                void* const storage = memory::FastMemAlloc(
                    memory::kFastMem, sizeof(ScheduleList), nullptr);
                state.list = static_cast<ScheduleList*>(storage);
                state.cleanup = true;
                if (storage != nullptr) {
                    auto* const list = ::new (storage) ScheduleList;
                    list->Initialize();
                }
                // The original does not cap listCount at eight. Keep its
                // DWORD-indexed store rather than assuming an array bound.
                StoreWord(state.schedule,
                    static_cast<unsigned>(offsetof(Schedule, lists)) +
                        index * sizeof(ScheduleList*), state.list);
                // 646a57 reloads count after publication, before disarming.
                limit = state.schedule->listCount;
                ++index;
                state.cleanup = false;
            }
        },
        [](void* payload) {
            auto& state = *static_cast<Construction*>(payload);
            if (state.cleanup && state.list != nullptr) {
                state.cleanup = false;
                memory::FastMemFree(memory::kFastMem, state.list,
                                    sizeof(ScheduleList), nullptr);
            }
        }, &construction);
    return schedule;
}

}  // namespace nfs::sim

namespace nfs::dead {
void* NFS_THISCALL Construct_6469c0(void* self, int count) {
    return sim::Schedule::Construct(self, count);
}
}

NFS_BIND_CODE(0x006469c0, nfs::dead::Construct_6469c0);
NFS_DIAGNOSTIC_CODE(0x006469c0, nfs::dead::Construct_6469c0);
