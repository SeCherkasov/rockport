#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/runtime/diagnostics/diagnostic_report_text.h"
#include "platform/imports.h"
#include "game/string/numbers/integer_text.h"
#include "game/string/formatting/formatter.h"
#include "game/runtime/diagnostics/diagnostic_dialog.h"
#include "game/thread/runtime_locks.h"
#include "game/string/byte_string.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {
using Hook = int(int, char*, int*);
using AssertionFormat = int(char*, const char*, ...);
using ModuleLoad = void* NFS_STDCALL(const char*);
using SymbolFind = void* NFS_STDCALL(void*, const char*);
using AtomicChange = int NFS_STDCALL(volatile int*);
using DebugOutput = void NFS_STDCALL(const char*);
using FileWrite = int NFS_STDCALL(void*, const void*, unsigned, unsigned*, void*);
struct __attribute__((may_alias)) HookLink {
    HookLink* volatile previous;
    HookLink* volatile next;
    volatile unsigned registrations;
    Hook* volatile callback;
};
static_assert(sizeof(HookLink) == 16);
static_assert(offsetof(HookLink, next) == 4);
static_assert(offsetof(HookLink, callback) == 12);
char* Text(unsigned address) { return reinterpret_cast<char*>(address); }
template<class Signature> Signature* Import(unsigned address) {
    return *reinterpret_cast<Signature* volatile*>(address);
}
struct [[gnu::may_alias]] ReportConfiguration {
    volatile int assertionDepth;
    volatile unsigned modes[3];
    volatile unsigned fileHandles[3];
};
static_assert(sizeof(ReportConfiguration) == 28);
static_assert(alignof(ReportConfiguration) == 4);
static_assert(offsetof(ReportConfiguration, modes) == 4);
static_assert(offsetof(ReportConfiguration, fileHandles) == 16);

ReportConfiguration& Configuration() {
    static constinit ReportConfiguration configuration{
        -1, {2u, 4u, 4u}, {~0u, ~0u, ~0u}
    };
    return configuration;
}
volatile int* AssertionDepth() {
    return &Configuration().assertionDepth;
}
HookLink* volatile& Hooks() {
    return *OpaqueAt<HookLink* volatile>(NFS_AT(bss_009C530C));
}
Hook* volatile& SingleHook() {
    return *OpaqueAt<Hook* volatile>(NFS_AT(bss_009C5308));
}
AssertionFormat* volatile& RecursiveFormatter() {
    static constinit AssertionFormat* formatter = nullptr;
    return formatter;
}
unsigned Mode(int kind) {
    return Configuration().modes[kind];
}
unsigned FileHandle(int kind) {
    return Configuration().fileHandles[kind];
}
void FinishAssertion(const volatile DiagnosticReportArguments& input) {
    if (input.kind == 2)
        Import<AtomicChange>(NFS_IMPORT_AT(InterlockedDecrement))(AssertionDepth());
}
int RecursiveAssertion(const volatile DiagnosticReportArguments& input,
                       DiagnosticReportBuffers& buffers) {
    if (RecursiveFormatter() == nullptr) {
        void* const module = Import<ModuleLoad>(NFS_IMPORT_AT(LoadLibraryA))(
            Text(NFS_AT(rdata_008BCDB0)));
        if (module == nullptr)
            return -1;
        RecursiveFormatter() = reinterpret_cast<AssertionFormat*>(
            Import<SymbolFind>(NFS_IMPORT_AT(GetProcAddress))(
                module, ReportText().recursiveFormatterName));
        if (RecursiveFormatter() == nullptr)
            return -1;
    }
    RecursiveFormatter()(buffers.output, ReportText().recursiveAssertionFormat,
                         input.file, input.line);
    Import<DebugOutput>(NFS_IMPORT_AT(OutputDebugStringA))(buffers.output);
    Import<AtomicChange>(NFS_IMPORT_AT(InterlockedDecrement))(AssertionDepth());
    DiagnosticDialog::Break();
    return -1;
}
void FormatMessage(const volatile DiagnosticReportArguments& input,
                   DiagnosticReportBuffers& buffers) {
    if (input.format != nullptr) {
        auto arguments = reinterpret_cast<__builtin_va_list>(
            reinterpret_cast<unsigned>(const_cast<DiagnosticReportArguments*>(&input)) + 20u);
        if (::nfs::str::format::PrintfFormatter::FormatBounded(buffers.message, 0xfeb, input.format, arguments) < 0)
            str::bytes::Copy(buffers.message, ReportText().formatFailure);
    }
    if (input.kind == 2) {
        const char* const prefix = input.format != nullptr
            ? ReportText().assertionPrefix : ReportText().assertionFailure;
        str::bytes::Copy(buffers.assembled, prefix);
    }
    str::bytes::Append(buffers.assembled, buffers.message);
    if (input.kind == 2) {
        if ((Mode(input.kind) & 1u) != 0u)
            str::bytes::Append(buffers.assembled, ReportText().fileCarriageReturn);
        str::bytes::Append(buffers.assembled, Text(NFS_AT(lineFeedToken)));
    }
    if (input.file != nullptr) {
        if (::nfs::str::format::PrintfFormatter::PrintBounded(buffers.output, 0x1000,
                ReportText().fileAndLineFormat, input.file, input.line, buffers.assembled) < 0)
            str::bytes::Copy(buffers.output, ReportText().formatFailure);
    } else {
        str::bytes::Copy(buffers.output, buffers.assembled);
    }
}
struct HookWalk {
    const volatile DiagnosticReportArguments& input;
    DiagnosticReportBuffers& buffers;
    volatile int* reply;
    bool handled = false;
    int heldReply = 0;
};
void WalkLocked(void* payload) {
    auto& walk = *static_cast<HookWalk*>(payload);
    HookLink* cursor = Hooks();
    while (cursor != nullptr) {
        // The cursor belongs to this invocation; the link is fresh after a
        // callback that may remove/promote registrations in the shared list.
        asm volatile("" : "+r"(cursor) : : "memory");
        if (cursor->callback(walk.input.kind, walk.buffers.output,
                             const_cast<int*>(walk.reply)) != 0) {
            FinishAssertion(walk.input);
            walk.heldReply = *walk.reply;
            walk.handled = true;
            return;
        }
        cursor = cursor->next;
    }
}
void UnlockHooks(void*) { thread::ThreadRuntimeLocks::Unlock(15); }
void WriteConfiguredFile(const volatile DiagnosticReportArguments& input,
                         DiagnosticReportBuffers& buffers) {
    if ((Mode(input.kind) & 1u) == 0u || FileHandle(input.kind) == ~0u)
        return;
    unsigned written;
    const unsigned bytes = str::bytes::Length(buffers.output);
    // Length may report/call back: fetch both the kind and handle afterwards.
    const unsigned handle = FileHandle(input.kind);
    Import<FileWrite>(NFS_IMPORT_AT(WriteFile))(
        reinterpret_cast<void*>(handle), buffers.output, bytes, &written, nullptr);
}
int Dispatch(const volatile DiagnosticReportArguments& input,
             DiagnosticReportBuffers& buffers, volatile int* reply) {
    if (Hooks() != nullptr) {
        thread::ThreadRuntimeLocks::Lock(15);
        HookWalk walk{input, buffers, reply};
        // Native scope 8BCDC0 starts only after Lock returns. Its sole credit
        // runs Unlock15 on exhaustion, handled return, and non-C++ unwind.
        platform::RunWithRuntimeCleanup(WalkLocked, UnlockHooks, &walk);
        if (walk.handled)
            return walk.heldReply;
    }
    if (SingleHook() != nullptr &&
        SingleHook()(input.kind, buffers.output, const_cast<int*>(reply)) != 0) {
        FinishAssertion(input);
        return *reply;
    }
    WriteConfiguredFile(input, buffers);
    if ((Mode(input.kind) & 2u) != 0u)
        Import<DebugOutput>(NFS_IMPORT_AT(OutputDebugStringA))(buffers.output);
    if ((Mode(input.kind) & 4u) != 0u) {
        char lineStorage[20];
        char* line = nullptr;
        if (input.line != 0)
            line = str::numbers::FormatSigned(input.line, lineStorage, 10);
        *reply = DiagnosticDialog::Show(input.kind, input.file, line,
                                      const_cast<char*>(input.module), buffers.message);
        FinishAssertion(input);
        return *reply;
    }
    FinishAssertion(input);
    return 0;
}
}  // namespace
int DiagnosticReport::RunIncoming(const volatile DiagnosticReportArguments* incoming,
                                  DiagnosticReportBuffers* storage,
                                  volatile int* hookReply, int carriedReply) {
    // The front captured the native uninitialized slot with an asm operand.
    // Re-publishing those exact bits makes every C++ read defined, including a
    // hook that handles a message without writing its output word.
    *hookReply = carriedReply;
    DiagnosticReportBuffers& buffers = *storage;
    for (unsigned i = 0; i != 0x1000u; ++i) buffers.assembled[i] = 0;
    for (unsigned i = 0; i != 0x1000u; ++i) buffers.output[i] = 0;
    for (unsigned i = 0; i != 0x1000u; ++i) buffers.message[i] = 0;
    const volatile DiagnosticReportArguments& input = *incoming;
    if (input.kind < 0 || input.kind >= 3)
        return -1;
    if (input.kind == 2 &&
        Import<AtomicChange>(NFS_IMPORT_AT(InterlockedIncrement))(AssertionDepth()) > 0)
        return RecursiveAssertion(input, buffers);
    FormatMessage(input, buffers);
    return Dispatch(input, buffers, hookReply);
}
}  // namespace nfs::runtime
