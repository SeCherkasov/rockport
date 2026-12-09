#include "game/thread/runtime_locks.h"
#include "platform/imports.h"
#include "game/runtime/signal_actions_detail.h"
#include "game/runtime/thread_errors.h"
#include "game/memory/byte_memory.h"
#include "game/memory/runtime_memory.h"
#include "platform/files.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
namespace signal_detail {
namespace {

unsigned FailInstall() {
    ThreadErrors::Number() = 22;
    return 0xffffffffu;
}

volatile unsigned& ConsoleHandlerInstalled() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BAE80));
}

unsigned TableBytes() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(data_00906800));
}

int RegisterConsoleHandler() {
    using ControlHandler = int NFS_STDCALL(int);
    using Register = int NFS_STDCALL(ControlHandler*, int);
    // This is the existing mirrored two-word import adapter on both targets.
    Register* const install = *reinterpret_cast<Register* const volatile*>(
        NFS_IMPORT_AT(SetConsoleCtrlHandler));
    return install(&ConsoleSignalEntries::Capture, 1);
}

struct ProcessInstallation {
    volatile unsigned* incoming;
    bool failed;
    unsigned previous;
};

void InstallProcessAction(void* payload) {
    auto& installation = *static_cast<ProcessInstallation*>(payload);
    volatile unsigned* const incoming = installation.incoming;
    if ((incoming[0] == 2 || incoming[0] == 21) &&
        ConsoleHandlerInstalled() == 0) {
        if (RegisterConsoleHandler() == 1) {
            ConsoleHandlerInstalled() = 1;
        } else {
            const unsigned error = ::nfs::platform::files::LastError();
            ThreadErrors::SystemCode() = error;
            installation.failed = true;
            return;
        }
    }
    // Both the selected signal and new action are read after registration.
    volatile unsigned* const slot = ProcessSlot(static_cast<int>(incoming[0]));
    if (slot != nullptr) {
        installation.previous = *slot;
        *slot = incoming[1];
    }
}

unsigned InstallThreadAction(volatile unsigned* incoming) {
    ThreadRecord* const record = ThreadRecord::Current();
    if (SignalThread(record).signalActions == DefaultTable()) {
        SignalThread(record).signalActions = static_cast<SignalAction*>(
            ::nfs::memory::runtime::Allocate(TableBytes()));
        if (SignalThread(record).signalActions == nullptr) {
            return FailInstall();
        }
        const unsigned bytes = TableBytes();
        ::nfs::memory::Copy(SignalThread(record).signalActions, DefaultTable(), bytes);
    }
    SignalAction* const table = SignalThread(record).signalActions;
    SignalAction* const found = SignalActions::Find(
        static_cast<int>(incoming[0]), table);
    if (found == nullptr) {
        return FailInstall();
    }
    unsigned entry = reinterpret_cast<unsigned>(found);
    const unsigned previous = ActionAt(entry).handler;
    while (ActionAt(entry).signal == static_cast<int>(incoming[0])) {
        ActionAt(entry).handler = incoming[1];
        entry += sizeof(SignalAction);
        const unsigned count = TableCount();
        const unsigned end = reinterpret_cast<unsigned>(SignalThread(record).signalActions) +
                             count * sizeof(SignalAction);
        if (entry >= end) {
            break;
        }
    }
    return previous;
}

}  // namespace

unsigned TableCount() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(data_00906804));
}

unsigned FloatingPointStart() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(data_009067F8));
}

unsigned FloatingPointCount() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(data_009067FC));
}

volatile unsigned* ProcessSlot(int signal) {
    switch (signal) {
        case 2: return reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BAE70));
        case 15: return reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BAE7C));
        case 21: return reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BAE74));
        case 22: return reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BAE78));
        default: return nullptr;
    }
}

void UnlockProcessSignals(void*) {
    ::nfs::thread::ThreadRuntimeLocks::Unlock(0);
}

__attribute__((noipa)) unsigned InstallIncoming(volatile unsigned* incoming,
                                               unsigned previous) {
    if (incoming[1] == 4 || incoming[1] == 3) {
        return FailInstall();
    }
    if (incoming[0] == 2 || incoming[0] == 21 ||
        incoming[0] == 22 || incoming[0] == 15) {
        ::nfs::thread::ThreadRuntimeLocks::Lock(0);
        ProcessInstallation installation{incoming, false, previous};
        // A callback may leave no selected process slot. In that case the
        // native parent word carried by the public front remains the reply.
        ::nfs::platform::RunWithRuntimeCleanup(
            &InstallProcessAction, &UnlockProcessSignals, &installation);
        return installation.failed ? FailInstall() : installation.previous;
    }
    if (incoming[0] != 8 && incoming[0] != 4 && incoming[0] != 11) {
        return FailInstall();
    }
    return InstallThreadAction(incoming);
}

}  // namespace signal_detail

SignalAction* SignalActions::Find(int signal, SignalAction* table) {
    const unsigned base = reinterpret_cast<unsigned>(table);
    unsigned entry = base;
    for (;;) {
        if (signal_detail::ActionAt(entry).signal == signal) {
            break;
        }
        entry += sizeof(SignalAction);
        if (entry >= base + signal_detail::TableCount() * sizeof(SignalAction)) {
            break;
        }
    }
    if (entry < base + signal_detail::TableCount() * sizeof(SignalAction) &&
        signal_detail::ActionAt(entry).signal == signal) {
        return reinterpret_cast<SignalAction*>(entry);
    }
    return nullptr;
}

}  // namespace nfs::runtime
