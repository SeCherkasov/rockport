#pragma once
#include "core/original.h"

namespace nfs::frontend {

struct FEPackage;
struct ScreenPackageStack;

struct ScreenEventQueue {
    // Queueing returns the new queue count. A broadcast returns the last
    // count, or the active list address word when the list was empty.
    static unsigned QueueForName(const ScreenPackageStack* stack, void* key,
                                 const char* name, int command, int extra);
    static unsigned QueueForName(const ScreenPackageStack* stack, unsigned message,
                                 const char* name, int command, int extra) {
        return QueueForName(stack, reinterpret_cast<void*>(message), name, command, extra);
    }
    static unsigned QueueForPackage(const ScreenPackageStack* stack, void* key,
                                    FEPackage* package, int command, int extra);
    static unsigned QueueWithDefaultCommand(const ScreenPackageStack* stack, void* key,
                                            const char* name, int command);
    static unsigned QueueWithDefaultCommand(const ScreenPackageStack* stack, unsigned message,
                                            const char* name, int command) {
        return QueueWithDefaultCommand(stack, reinterpret_cast<void*>(message), name, command);
    }
};

// The payload word can hold an object pointer or a message key. A null name
// broadcasts through the dispatcher's registered screen chain.
void* NFS_THISCALL PostScreenEvent(void* dispatcher, void* payload, const char* name,
                                  int status);
}  // namespace nfs::frontend
