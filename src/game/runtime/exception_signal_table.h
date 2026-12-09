#pragma once

#include "game/runtime/signal_actions.h"

namespace nfs::runtime {
struct ExceptionFilterArguments;
struct ExceptionLookupArguments;

// Per-thread exception-code actions share the signal table's twelve-byte rows.
// Delivery restores the saved thread state only after a normal handler return.
class ExceptionSignalTable final {
public:
    static int Filter(unsigned code, void* pointers)
        __asm__("nfs_runtime_filter_exception");
    static int FilterCpp(unsigned code, void* pointers);
    static SignalAction* Find(unsigned code, SignalAction* table);
private:
    static int FilterIncoming(const volatile ExceptionFilterArguments& input);
    static SignalAction* FindIncoming(const volatile ExceptionLookupArguments& input);
};
} // namespace nfs::runtime
