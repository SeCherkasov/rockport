#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/diagnostics/security_failure_report.h"
#include "platform/imports.h"
#include "core/original_data/shared/objects.h"
#include "game/lua/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/runtime/diagnostics/diagnostic_dialog.h"
#include "game/runtime/message_dialog.h"
#include "game/string/byte_string.h"
#include "core/original.h"

namespace nfs::runtime {
namespace {
using UserHandler = void(int, void*);
using ModuleName = unsigned NFS_STDCALL(void*, char*, unsigned);

UserHandler* ReadUserHandler() {
    return *reinterpret_cast<UserHandler* volatile*>(NFS_AT_INT(bss_009BAF48));
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

char* ModuleBuffer(volatile SecurityFailureFrame& frame) {
    return const_cast<char*>(frame.module);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
int SecurityFailureReport::HasUserHandler() {
    return ReadUserHandler() != nullptr ? 1 : 0;
}

__attribute__((noipa, force_align_arg_pointer))
void SecurityFailureReport::InvokeUserHandlerIncoming(
    const volatile SecurityFailureArguments* input) {
    // Native pushes data, then code, and only then reads the callback slot.
    void* const data = input->data;
    const int code = input->code;
    UserHandler* const handler = ReadUserHandler();
    handler(code, data);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned SecurityFailureReport::PrepareDialogIncoming(
    const volatile SecurityFailureArguments* input,
    volatile SecurityFailureFrame* frame) {
    frame->code = input->code;
    if (frame->code == 1) {
        frame->title = Text(NFS_AT_INT(rdata_008BEF90));
        frame->text = Text(NFS_AT_INT(rdata_008BEEF0));
        frame->textLength = 0xb9u;
    } else {
        frame->title = Text(NFS_AT_INT(rdata_008BF064));
        frame->text = Text(NFS_AT_INT(rdata_008BEFB0));
        frame->textLength = 0xd4u;
    }
    const int reply = DiagnosticReport::Report(
        1, nullptr, 0, nullptr, Text(NFS_AT_INT(singleStringFormat)), frame->text);
    if (reply == 1) {
        DiagnosticDialog::Break();
    }

    frame->moduleEnd = 0;
    char* const module = ModuleBuffer(*frame);
    ModuleName* const moduleName =
        *reinterpret_cast<ModuleName**>(static_cast<int>(NFS_IMPORT_AT(GetModuleFileNameA)));
    if (moduleName(nullptr, module, 0x104u) == 0u) {
        str::bytes::Copy(module, Text(NFS_AT_INT(rdata_008B9170)));
    }
    frame->programName = module;
    if (str::bytes::Length(module) + 0xbu > 0x3cu) {
        const unsigned length = str::bytes::Length(module);
        const unsigned suffix =
            reinterpret_cast<unsigned>(frame->programName) + length - 0x31u;
        frame->programName = reinterpret_cast<char*>(suffix);
        str::bytes::CopyPadded(frame->programName,
                               Text(NFS_AT_INT(rdata_008A40D8)), 3u);
    }
    const unsigned nameLength = str::bytes::Length(frame->programName);
    return (frame->textLength + nameLength + 0xcu + 3u) & ~3u;
}

__attribute__((noipa, force_align_arg_pointer))
void SecurityFailureReport::ShowDialog(volatile SecurityFailureFrame* frame) {
    str::bytes::Copy(frame->message, frame->title);
    str::bytes::Append(frame->message, Text(NFS_AT_INT(rdata_008B9128, 0x28)));
    str::bytes::Append(frame->message, Text(NFS_AT_INT(rdata_008BEEE4)));
    str::bytes::Append(frame->message, frame->programName);
    str::bytes::Append(frame->message, Text(NFS_AT_INT(rdata_008B9128, 0x28)));
    str::bytes::Append(frame->message, frame->text);
    RuntimeMessageDialog::Show(frame->message, Text(NFS_AT_INT(rdata_008B9128)),
                               0x12010u);
}
}  // namespace nfs::runtime
