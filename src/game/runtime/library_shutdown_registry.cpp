#include "game/runtime/original_data/objects.h"
#include "game/runtime/library_shutdown_registry.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {
constexpr unsigned kSlotCount = 64;
unsigned TableAddress() { return ::nfs::runtime::kLibraryShutdownCallbackSlots.Address(); }
unsigned& Slot(unsigned address) { return *OpaqueAt<unsigned>(address); }

// The callbacks have a void semantic API. Tail-enter the actual callback with
// EAX holding its sampled address, then carry its physical EAX to the caller.
__attribute__((naked, noipa)) unsigned InvokeCallback(
    LibraryShutdownRegistry::Callback*) {
    asm volatile("movl 4(%esp),%eax\n\tjmp *%eax");
}
}

unsigned LibraryShutdownRegistry::Register(Callback* callback) {
    const unsigned value = reinterpret_cast<unsigned>(callback);
    const unsigned first = TableAddress();
    const unsigned end = first + kSlotCount * 4u;
    for (unsigned slot = first; slot != end; slot += 4u) {
        if (Slot(slot) == value) return slot;
    }
    unsigned index = 0;
    for (; index < kSlotCount; ++index) {
        if (Slot(first + index * 4u) == 0) {
            Slot(first + index * 4u) = value;
            return index;
        }
    }
    return index;
}

int LibraryShutdownRegistry::Unregister(Callback* callback) {
    const unsigned value = reinterpret_cast<unsigned>(callback);
    const unsigned first = TableAddress();
    for (int index = 0; index < static_cast<int>(kSlotCount); ++index) {
        if (Slot(first + static_cast<unsigned>(index) * 4u) == value) {
            Slot(first + static_cast<unsigned>(index) * 4u) = 0;
            return index;
        }
    }
    return kSlotCount;
}

unsigned LibraryShutdownRegistry::Invoke() {
    const unsigned first = TableAddress();
    unsigned slot = first + (kSlotCount - 1u) * 4u;
    unsigned result;
    do {
        result = Slot(slot);
        if (result != 0) result = InvokeCallback(reinterpret_cast<Callback*>(result));
        // Clear after invocation: callbacks may register or remove callbacks,
        // including the slot currently being visited, or invoke this walk.
        Slot(slot) = 0;
        slot -= 4u;
    } while (static_cast<int>(slot) >= static_cast<int>(first));
    return result;
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x008621ee, nfs::runtime::LibraryShutdownRegistry::Register);
NFS_DIAGNOSTIC_CODE(0x008621ee, nfs::runtime::LibraryShutdownRegistry::Register);
NFS_BIND_CODE(0x00862224, nfs::runtime::LibraryShutdownRegistry::Unregister);
NFS_DIAGNOSTIC_CODE(0x00862224, nfs::runtime::LibraryShutdownRegistry::Unregister);
NFS_BIND_CODE(0x008621d0, nfs::runtime::LibraryShutdownRegistry::Invoke);
NFS_DIAGNOSTIC_CODE(0x008621d0, nfs::runtime::LibraryShutdownRegistry::Invoke);
