#include "core/original_data/shared/text_tokens.h"
#include "game/thread/thread_output.h"
#include "game/file/streams/static_streams.h"

#include <stdarg.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/file/streams/synchronization.h"
#include "game/string/formatting/formatter.h"
#include "platform/threads.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/thread/original_data/objects.h"

namespace nfs::thread {
namespace {
ThreadOutput::Hook* volatile& HookSlot() {
    return *reinterpret_cast<ThreadOutput::Hook* volatile*>(NFS_AT(data_009076BC));
}

const char* TextFormat() {
    return reinterpret_cast<const char*>(NFS_AT(singleStringFormat));
}

// The formatter's three words stay pending through the hook's two words.
// In particular, the formatter can replace the hook before it is loaded.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
FormatAndDispatch(char* buffer, const char* format, void* arguments) {
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    asm volatile(
        "push %%ebx\n\t"
        "push %%esi\n\t"
        "push %%edi\n\t"
        "call %P[formatter]\n\t"
        "push %%edi\n\t"
        "push %[textFormat]\n\t"
        "call *%c[hookSlot]\n\t"
        "add $20,%%esp"
        :
        : "b"(arguments), "S"(format), "D"(buffer),
          [formatter] "i"(&str::format::PrintfFormatter::FormatBuffer),
          [textFormat] "i"(NFS_AT(singleStringFormat)), [hookSlot] "i"(NFS_AT(data_009076BC))
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

ThreadOutput::Hook** ThreadOutput::CaptureHook(Hook** destination) {
    *destination = HookSlot();
    return destination;
}

void ThreadOutput::Printf(const char* format, ...) {
    char buffer[512];
    va_list arguments;
    va_start(arguments, format);
    FormatAndDispatch(buffer, format, arguments);
    va_end(arguments);
}

void ThreadOutput::Fatal(const char* format, ...) {
    char text[512];
    if (format != nullptr) {
        va_list arguments;
        va_start(arguments, format);
        str::format::PrintfFormatter::FormatBuffer(text, format, arguments);
        va_end(arguments);
    } else {
        text[0] = '\0';
    }

    str::format::PrintfFormatter::PrintStandard(TextFormat(), text);
    file::StreamSynchronization::Flush(
        file::StandardOutputStream());
    __asm__ volatile("int3");
}

int __attribute__((noipa, optimize("no-optimize-sibling-calls")))
ThreadOutput::PrintConsole([[maybe_unused]] void* channel, const char* text) {
    return str::format::PrintfFormatter::PrintStandard(TextFormat(), text);
}

void __attribute__((noipa, optimize("no-optimize-sibling-calls")))
ThreadOutput::PrintDebugger([[maybe_unused]] void* channel, const char* text) {
    platform::WriteDebuggerText(text);
}

}  // namespace nfs::thread

NFS_BIND_CODE(0x007ec150, nfs::thread::ThreadOutput::CaptureHook);
NFS_DIAGNOSTIC_CODE(0x007ec150, nfs::thread::ThreadOutput::CaptureHook);
NFS_BIND_CODE(0x007ec160, nfs::thread::ThreadOutput::Printf);
NFS_DIAGNOSTIC_CODE(0x007ec160, nfs::thread::ThreadOutput::Printf);
NFS_BIND_CODE(0x007ec0f0, nfs::thread::ThreadOutput::Fatal);
NFS_DIAGNOSTIC_CODE(0x007ec0f0, nfs::thread::ThreadOutput::Fatal);
NFS_BIND_CODE(0x007f3ae4, nfs::thread::ThreadOutput::PrintConsole);
NFS_DIAGNOSTIC_CODE(0x007f3ae4, nfs::thread::ThreadOutput::PrintConsole);
NFS_BIND_CODE(0x007f3af8, nfs::thread::ThreadOutput::PrintDebugger);
NFS_DIAGNOSTIC_CODE(0x007f3af8, nfs::thread::ThreadOutput::PrintDebugger);
