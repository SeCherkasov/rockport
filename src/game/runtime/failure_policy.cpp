#include "game/runtime/failure_policy.h"
#include "game/runtime/runtime_messages.h"
#include "game/runtime/process_shutdown.h"
#include "game/runtime/signal_actions.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
struct __attribute__((may_alias)) FailureArguments { int code; };
static_assert(sizeof(FailureArguments) == 4);
namespace {
using ExitAction = void(int);
using PureCallAction = void();
volatile int& ErrorMode() {
    return *reinterpret_cast<volatile int*>(NFS_AT(bss_009BA9EC));
}
ExitAction* volatile& ConfiguredExit() {
    return *reinterpret_cast<ExitAction* volatile*>(NFS_AT(data_0090622C));
}
PureCallAction* volatile& PureCallHandler() {
    return *reinterpret_cast<PureCallAction* volatile*>(NFS_AT(bss_009BA9F8));
}
}

__attribute__((noipa)) void FailurePolicy::ReportIncoming(
    const volatile FailureArguments& input) {
    if (ErrorMode() != 2) RuntimeMessages::Banner();
    // Banner callbacks can alias the original incoming code word.
    RuntimeMessages::Write(input.code);
    // Reporting may replace the configured exit action.
    ConfiguredExit()(0xff);
}

void FailurePolicy::PureVirtualCall() {
    // Native tests and calls through distinct reads of this shared slot.
    if (PureCallHandler() != nullptr) PureCallHandler()();
    ReportAndExit(0x19);
}

void FailurePolicy::Abort() {
    RuntimeMessages::Write(0x0a);
    SignalActions::Raise(0x16);
    ProcessShutdown::ExitWithoutRegisteredCallbacks(3);
}
} // namespace nfs::runtime
