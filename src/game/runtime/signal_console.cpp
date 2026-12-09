#include "game/thread/runtime_locks.h"
#include "game/runtime/signal_actions_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::runtime {
namespace {

struct ConsoleDelivery {
    const volatile int* incoming;
    unsigned handler;
    int signal;
};

void ConsumeConsoleAction(void* payload) {
    auto& delivery = *static_cast<ConsoleDelivery*>(payload);
    // Native 7DCE54 reads the real event only after acquiring lock zero.
    delivery.signal = *delivery.incoming == 0 ? 2 : 21;
    volatile unsigned* const slot = signal_detail::ProcessSlot(delivery.signal);
    delivery.handler = *slot;
    if (delivery.handler != 0 && delivery.handler != 1) {
        *slot = 0;
    }
}

}  // namespace

int SignalActions::CaptureConsoleIncoming(const volatile int* event) {
    ::nfs::thread::ThreadRuntimeLocks::Lock(0);
    ConsoleDelivery delivery{event, 0, 0};
    // The cleanup credit starts after Lock succeeds and ends before the
    // user callback. It releases the lock on normal and native unwind paths.
    ::nfs::platform::RunWithRuntimeCleanup(&ConsumeConsoleAction,
        &signal_detail::UnlockProcessSignals, &delivery);
    if (delivery.handler == 0) {
        return 0;
    }
    if (delivery.handler != 1) {
        using Handler = void(int);
        reinterpret_cast<Handler*>(delivery.handler)(delivery.signal);
    }
    return 1;
}

int SignalActions::CaptureConsoleEvent(int event) {
    return CaptureConsoleIncoming(&event);
}

}  // namespace nfs::runtime
