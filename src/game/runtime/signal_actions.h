#pragma once
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) SignalAction {
    unsigned exceptionCode;
    int signal;
    unsigned handler;
};
static_assert(sizeof(SignalAction) == 12);
static_assert(offsetof(SignalAction, handler) == 8);

class SignalActions {
public:
    static unsigned Install(int signal, unsigned action);
    static int Raise(int signal);
    static int CaptureConsoleEvent(int event);
    static SignalAction* Find(int signal, SignalAction* table);

private:
    friend struct ConsoleSignalEntries;
    static int CaptureConsoleIncoming(const volatile int* event);
};
}  // namespace nfs::runtime
