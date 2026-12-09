#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/diagnostic_report_text.h"
#include "platform/imports.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/formatting/formatter.h"
#include "game/runtime/diagnostics/diagnostic_dialog.h"
#include "game/runtime/message_dialog.h"
#include "game/runtime/process_shutdown.h"
#include "game/runtime/signal_actions.h"
#include "game/string/byte_string.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {
using ModuleFileName = unsigned NFS_STDCALL(void*, char*, unsigned);
using DebugBreak = void NFS_STDCALL();
// The existing variadic formatter consumes these three words then %s values.
// Its implementation remains outside the diagnostic-dialog responsibility.
char* Text(unsigned address) { return reinterpret_cast<char*>(address); }
const char* Empty() { return ::nfs::shared::EmptyText(); }
namespace kind_names {
extern const char warning[] __asm__("rdata_008BCCEC");
extern const char assertion[] __asm__("rdata_008BCCD8");
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
const char* const table[] = {warning, ::nfs::copy::sharedErrorText, assertion};
#else
extern const char error[] __asm__("rdata_008B665C");
const char* const table[] = {warning, error, assertion};
#endif
}  // namespace kind_names
const char* KindName(int kind) {
    const char* const volatile* const names = kind_names::table;
    // DiagnosticReport admits kinds 0..2 before calling the dialog.
    return names[kind];
}
__attribute__((noipa)) char* ShortenName(char* text) {
    if (str::bytes::Length(text) > 64u) {
        text = text + str::bytes::Length(text) - 64u;
        str::bytes::CopyPadded(text, Text(NFS_AT(rdata_008A40D8)), 3u);
    }
    return text;
}
void ReportMissingMessage(const volatile DiagnosticDialogArguments& input) {
    if (input.message == nullptr && ::nfs::runtime::DiagnosticReport::Report(
            2, Text(NFS_AT(rdata_008BCCF4)), 0x23a, nullptr,
            Text(NFS_AT(rdata_008BCEE4))) == 1) {
        DiagnosticDialog::Break();
    }
}
char* ProgramName(char* storage) {
    auto* const getName = *reinterpret_cast<ModuleFileName**>(NFS_IMPORT_AT(GetModuleFileNameA));
    if (getName(nullptr, storage, 0x104u) == 0u)
        str::bytes::Copy(storage, Text(NFS_AT(rdata_008B9170)));
    return ShortenName(storage);
}
bool HasMessage(const volatile DiagnosticDialogArguments& input) {
    // A returning report does not turn the original null-message case into a
    // safe fallback. Keep its fresh byte read instead of a C++ null shortcut.
    const auto* message = reinterpret_cast<const volatile char*>(Opaque(input.message));
    return *message != '\0';
}
struct MessageParts {
    const char* note;
    const char* said;
    const char* expression;
    const char* gap;
    const char* lineText;
    const char* lineLabel;
    const char* fileText;
    const char* fileLabel;
    const char* moduleText;
    const char* moduleLabel;
};
MessageParts SelectParts(const volatile DiagnosticDialogArguments& input, char* module) {
    MessageParts parts;
    parts.note = input.kind == 2 ? Text(NFS_AT(rdata_008BCE70)) : Empty();
    parts.said = HasMessage(input) ? input.message : Empty();
    parts.expression = HasMessage(input) && input.kind == 2
        ? Text(NFS_AT(rdata_008BCE60)) : Empty();
    parts.gap = HasMessage(input) ? Text(NFS_AT(rdata_008B9128, 0x28)) : Empty();
    parts.lineText = input.line != nullptr ? input.line : Empty();
    parts.lineLabel = input.line != nullptr ? Text(NFS_AT(rdata_008BCE58)) : Empty();
    parts.fileText = input.file != nullptr ? input.file : Empty();
    parts.fileLabel = input.file != nullptr ? Text(NFS_AT(rdata_008BCE50)) : Empty();
    parts.moduleText = module != nullptr ? module : Empty();
    parts.moduleLabel = module != nullptr ? Text(NFS_AT(rdata_008BCE44)) : Empty();
    return parts;
}
void FormatMessage(char* output, const volatile DiagnosticDialogArguments& input,
                   char* program, char* module) {
    const MessageParts parts = SelectParts(input, module);
    if (::nfs::str::format::PrintfFormatter::PrintBounded(output, 0x1000u,
            Text(NFS_AT(rdata_008BCDF0)), KindName(input.kind), program,
            parts.moduleLabel, parts.moduleText, parts.fileLabel, parts.fileText,
            parts.lineLabel, parts.lineText, parts.gap, parts.expression,
            parts.said, parts.note) < 0) {
        str::bytes::Copy(output, ReportText().formatFailure);
    }
}
int PresentMessage(char* output) {
    const int answer = RuntimeMessageDialog::Show(
        output, Text(NFS_AT(rdata_008BCDCC)), 0x12012u);
    if (answer == 3) {
        SignalActions::Raise(0x16);
        ProcessShutdown::ExitWithoutRegisteredCallbacks(3);
    }
    return answer == 4 ? 1 : 0;
}
}  // namespace

void DiagnosticDialog::Break() {
    // Keep the existing platform import: LinuxDebugBreak traps; Windows may
    // return after its debugger handles the exception. No common signal policy.
    auto* const debugBreak = *reinterpret_cast<DebugBreak**>(NFS_IMPORT_AT(DebugBreak));
    debugBreak();
}
int DiagnosticDialog::ShowIncoming(const volatile DiagnosticDialogArguments* input) {
    const unsigned cookie = ::nfs::runtime::ReadSecurityCookie();
    ReportMissingMessage(*input);
    volatile char spare = '\0';
    (void)spare;
    char programStorage[0x104];
    char* const program = ProgramName(programStorage);
    // Module is captured only after program-name callbacks, then held while
    // shortening; all other original input words remain borrowed and fresh.
    char* module = input->module;
    if (module != nullptr)
        module = ShortenName(module);
    char output[0x1000];
    FormatMessage(output, *input, program, module);
    const int retry = PresentMessage(output);
    ::nfs::runtime::StackCookie::CheckNative(cookie);
    return retry;
}
}  // namespace nfs::runtime
