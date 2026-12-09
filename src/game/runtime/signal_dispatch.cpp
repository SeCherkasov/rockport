#include "game/runtime/process_shutdown.h"
#include "game/thread/runtime_locks.h"
#include "game/runtime/signal_actions_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::runtime::signal_detail {
namespace {

struct Delivery {
    volatile unsigned* incoming;
    ThreadRecord* thread;
    volatile unsigned* slot;
    unsigned handler;
    unsigned savedException;
    int savedCode;
    bool processLocked;
};

bool SelectDelivery(Delivery& delivery) {
    const int initialSignal = static_cast<int>(delivery.incoming[0]);
    delivery.slot = ProcessSlot(initialSignal);
    delivery.processLocked = delivery.slot != nullptr;
    if (!delivery.processLocked) {
        if (initialSignal != 4 && initialSignal != 8 && initialSignal != 11) {
            return false;
        }
        delivery.thread = ThreadRecord::Current();
        SignalAction* const table = SignalThread(delivery.thread).signalActions;
        SignalAction* const action = SignalActions::Find(
            static_cast<int>(delivery.incoming[0]), table);
        // The native path consumes +8 without adding a null-result policy.
        delivery.slot = reinterpret_cast<volatile unsigned*>(
            reinterpret_cast<unsigned>(action) + offsetof(SignalAction, handler));
    }
    delivery.handler = *delivery.slot;
    return true;
}

bool IsThreadSignal(volatile unsigned* incoming) {
    return incoming[0] == 8 || incoming[0] == 11 || incoming[0] == 4;
}

void ConsumeAction(void* payload) {
    auto& delivery = *static_cast<Delivery*>(payload);
    if (IsThreadSignal(delivery.incoming)) {
        delivery.savedException = SignalThread(delivery.thread).signalException;
        SignalThread(delivery.thread).signalException = 0;
        if (delivery.incoming[0] == 8) {
            delivery.savedCode = SignalThread(delivery.thread).floatingPointSignalCode;
            SignalThread(delivery.thread).floatingPointSignalCode = 0x8c;
        }
    }
    if (delivery.incoming[0] == 8) {
        unsigned index = FloatingPointStart();
        while (static_cast<int>(index) <
               static_cast<int>(FloatingPointStart() + FloatingPointCount())) {
            const unsigned table = reinterpret_cast<unsigned>(
                SignalThread(delivery.thread).signalActions);
            ActionAt(table + index * sizeof(SignalAction)).handler = 0;
            ++index;
        }
    } else {
        *delivery.slot = 0;
    }
}

void ReleaseDeliveryLock(void* payload) {
    if (static_cast<Delivery*>(payload)->processLocked) {
        UnlockProcessSignals(nullptr);
    }
}

void InvokeHandler(Delivery& delivery) {
    if (delivery.incoming[0] == 8) {
        using FloatingPointHandler = void(int, int);
        const int code = SignalThread(delivery.thread).floatingPointSignalCode;
        reinterpret_cast<FloatingPointHandler*>(delivery.handler)(8, code);
    } else {
        using Handler = void(int);
        reinterpret_cast<Handler*>(delivery.handler)(
            static_cast<int>(delivery.incoming[0]));
    }
    // Restoration follows a normal callback return only. The native lock
    // scope has already ended, and does not protect this user callback.
    if (IsThreadSignal(delivery.incoming)) {
        SignalThread(delivery.thread).signalException = delivery.savedException;
        if (delivery.incoming[0] == 8) {
            SignalThread(delivery.thread).floatingPointSignalCode = delivery.savedCode;
        }
    }
}

}  // namespace

__attribute__((noipa)) int RaiseIncoming(volatile unsigned* incoming,
                                        ThreadRecord* thread,
                                        unsigned savedException, int savedCode) {
    Delivery delivery;
    delivery.incoming = incoming;
    delivery.thread = thread;
    delivery.savedException = savedException;
    delivery.savedCode = savedCode;
    if (!SelectDelivery(delivery)) {
        return -1;
    }
    if (delivery.handler == 1) {
        return 0;
    }
    if (delivery.handler == 0) {
        ::nfs::runtime::ProcessShutdown::Run(3, 1, 0);
    }
    if (delivery.processLocked) {
        ::nfs::thread::ThreadRuntimeLocks::Lock(0);
    }
    ::nfs::platform::RunWithRuntimeCleanup(
        &ConsumeAction, &ReleaseDeliveryLock, &delivery);
    InvokeHandler(delivery);
    return 0;
}

}  // namespace nfs::runtime::signal_detail
