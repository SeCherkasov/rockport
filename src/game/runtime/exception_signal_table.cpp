#include "game/runtime/exception_signal_table.h"
#include "platform/imports.h"
#include "game/runtime/signal_actions_detail.h"
#include "core/original.h"
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) ExceptionFilterArguments {
    unsigned code;
    void* pointers;
};
struct __attribute__((may_alias)) ExceptionLookupArguments {
    unsigned code;
    SignalAction* table;
};
static_assert(sizeof(ExceptionFilterArguments) == 8);
static_assert(offsetof(ExceptionFilterArguments, pointers) == 4);
static_assert(sizeof(ExceptionLookupArguments) == 8);
static_assert(offsetof(ExceptionLookupArguments, table) == 4);
namespace {
using signal_detail::ActionAt;
using signal_detail::SignalThread;

unsigned TableEnd(const volatile ExceptionLookupArguments& input) {
    const unsigned bytes = signal_detail::TableCount() * sizeof(SignalAction);
    // Native rereads the original table argument after loading the count.
    return reinterpret_cast<unsigned>(input.table) + bytes;
}

void ClearFloatingPointActions(ThreadRecord* thread) {
    unsigned index = signal_detail::FloatingPointStart();
    for (;;) {
        const unsigned first = signal_detail::FloatingPointStart();
        const unsigned count = signal_detail::FloatingPointCount();
        const unsigned end = first + count;
        if (__builtin_bit_cast(int, index) >= __builtin_bit_cast(int, end)) break;
        // A row store can alias the thread's table word or range globals.
        const unsigned table = reinterpret_cast<unsigned>(SignalThread(thread).signalActions);
        ActionAt(table + index * sizeof(SignalAction)).handler = 0;
        ++index;
    }
}

void SelectFloatingPointCode(ThreadRecord* thread, unsigned entry) {
    // Each comparison follows the previous table writes; unknown codes retain
    // the thread's current subcode rather than acquiring a new default.
    if (ActionAt(entry).exceptionCode == 0xc000008eu)
        SignalThread(thread).floatingPointSignalCode = 0x83;
    else if (ActionAt(entry).exceptionCode == 0xc0000090u)
        SignalThread(thread).floatingPointSignalCode = 0x81;
    else if (ActionAt(entry).exceptionCode == 0xc0000091u)
        SignalThread(thread).floatingPointSignalCode = 0x84;
    else if (ActionAt(entry).exceptionCode == 0xc0000093u)
        SignalThread(thread).floatingPointSignalCode = 0x85;
    else if (ActionAt(entry).exceptionCode == 0xc000008du)
        SignalThread(thread).floatingPointSignalCode = 0x82;
    else if (ActionAt(entry).exceptionCode == 0xc000008fu)
        SignalThread(thread).floatingPointSignalCode = 0x86;
    else if (ActionAt(entry).exceptionCode == 0xc0000092u)
        SignalThread(thread).floatingPointSignalCode = 0x8a;
}

void DeliverFloatingPoint(ThreadRecord* thread, unsigned entry, unsigned handler) {
    ClearFloatingPointActions(thread);
    const int savedCode = SignalThread(thread).floatingPointSignalCode;
    SelectFloatingPointCode(thread, entry);
    using Handler = void(int, int);
    reinterpret_cast<Handler*>(handler)(8, SignalThread(thread).floatingPointSignalCode);
    SignalThread(thread).floatingPointSignalCode = savedCode;
}

void DeliverSignal(unsigned entry, unsigned handler) {
    ActionAt(entry).handler = 0;
    using Handler = void(int);
    reinterpret_cast<Handler*>(handler)(ActionAt(entry).signal);
}
} // namespace

__attribute__((noipa)) SignalAction* ExceptionSignalTable::FindIncoming(
    const volatile ExceptionLookupArguments& input) {
    unsigned cursor = reinterpret_cast<unsigned>(input.table);
    // The first row is read even for a zero count. Native validates the bound
    // again on exit, with wrapping addresses and unsigned comparisons.
    for (;;) {
        const unsigned storedCode = ActionAt(cursor).exceptionCode;
        const unsigned wantedCode = input.code;
        if (storedCode == wantedCode) break;
        cursor += sizeof(SignalAction);
        if (cursor >= TableEnd(input)) break;
    }
    if (cursor >= TableEnd(input)) return nullptr;
    const unsigned storedCode = ActionAt(cursor).exceptionCode;
    const unsigned wantedCode = input.code;
    if (storedCode != wantedCode) return nullptr;
    return reinterpret_cast<SignalAction*>(cursor);
}

__attribute__((noipa)) int ExceptionSignalTable::FilterIncoming(
    const volatile ExceptionFilterArguments& input) {
    ThreadRecord* const thread = ThreadRecord::Current();
    SignalAction* const table = SignalThread(thread).signalActions;
    const unsigned code = input.code;
    SignalAction* const selected = Find(code, table);
    const unsigned entry = reinterpret_cast<unsigned>(selected);
    if (selected == nullptr || ActionAt(entry).handler == 0) {
        using Unhandled = int NFS_STDCALL(void*);
        // The pointer argument is read after Current and lookup, before the
        // import slot. Preserve the host's complete filter result.
        void* const pointers = input.pointers;
        Unhandled* const filter = *reinterpret_cast<Unhandled* volatile*>(
            NFS_IMPORT_AT(UnhandledExceptionFilter));
        return filter(pointers);
    }
    if (ActionAt(entry).handler == 5) {
        ActionAt(entry).handler = 0;
        return 1;
    }
    if (ActionAt(entry).handler == 1) return -1;

    const unsigned handler = ActionAt(entry).handler;
    const unsigned savedException = SignalThread(thread).signalException;
    SignalThread(thread).signalException = reinterpret_cast<unsigned>(input.pointers);
    if (ActionAt(entry).signal == 8)
        DeliverFloatingPoint(thread, entry, handler);
    else
        DeliverSignal(entry, handler);
    SignalThread(thread).signalException = savedException;
    return -1;
}
int ExceptionSignalTable::FilterCpp(unsigned code, void* pointers) {
    if (code != 0xe06d7363u) return 0;
    return Filter(code, pointers);
}

} // namespace nfs::runtime
