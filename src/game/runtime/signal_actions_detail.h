#pragma once

#include "game/runtime/signal_actions.h"
#include "game/runtime/original_data/objects.h"
#include "game/runtime/thread_record.h"
#include <cstddef>
#include "core/original.h"

namespace nfs::runtime {
struct ConsoleSignalEntries {
    static int NFS_STDCALL Capture(int event);
};
}  // namespace nfs::runtime

namespace nfs::runtime::signal_detail {

inline volatile ThreadRecord& SignalThread(ThreadRecord* record) {
    return *record;
}

inline SignalAction* DefaultTable() {
    return reinterpret_cast<copy::Data_00906770*>(NFS_AT(data_00906770))->signalActions;
}

inline volatile SignalAction& ActionAt(unsigned address) {
    return *reinterpret_cast<volatile SignalAction*>(address);
}

unsigned TableCount();
unsigned FloatingPointStart();
unsigned FloatingPointCount();
volatile unsigned* ProcessSlot(int signal);
void UnlockProcessSignals(void*);
unsigned InstallIncoming(volatile unsigned* incoming, unsigned previous);
int RaiseIncoming(volatile unsigned* incoming, ThreadRecord* thread,
                  unsigned savedException, int savedCode);

}  // namespace nfs::runtime::signal_detail
