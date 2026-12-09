#include "game/input/diagnostics/input_diagnostics.h"
#include "game/string/formatting/formatter.h"

#include "core/opaque.h"
#include "core/original.h"
#include "platform/threads.h"
#include "platform/window.h"

#include <cstdarg>

namespace nfs::input {
namespace {
using AliasHalf = unsigned short __attribute__((may_alias));
}

void InputDiagnostics::WriteDebugLine(const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    WriteDebugLineArguments(format, arguments);
    va_end(arguments);
}

void InputDiagnostics::WriteDebugLineArguments(const char* format,
                                              void* arguments) {
    char buffer[0x100];
    ::nfs::platform::window::FormatArguments(buffer, format, arguments);
    ::nfs::platform::WriteDebuggerText(buffer);
    ::nfs::platform::WriteDebuggerText("\r\n");
}

void InputDiagnostics::Broadcast(int channel, const char* format, void* arguments) {
    if (Channel(static_cast<unsigned>(channel))->enabled == 0u) {
        return;
    }
    char line[0x800];
    ::nfs::str::format::PrintfFormatter::FormatBounded(
        line, 0x800, format, static_cast<char*>(arguments));
    for (unsigned index = 0; index != 8u; ++index) {
        if (Device(index)->enabled != 0u) {
            DiagnosticPrintCallback* const callback = Device(index)->callback;
            if (callback != nullptr) {
                callback(channel, line);
            }
        }
    }
}

void InputDiagnostics::BroadcastWide(int channel, const void* format,
                                     void* arguments) {
    if (Channel(static_cast<unsigned>(channel))->enabled == 0u) {
        return;
    }
    alignas(2) unsigned char frame[0x1800];
    unsigned short* const wide = reinterpret_cast<unsigned short*>(frame);
    char* const line = reinterpret_cast<char*>(frame + 0x1000u);
    str::format::WidePrintfFormatter::ToBuffer(
        wide, 0x800, static_cast<const unsigned short*>(format),
        static_cast<char*>(arguments));
    unsigned source = reinterpret_cast<unsigned>(::nfs::Opaque(wide));
    unsigned destination = reinterpret_cast<unsigned>(::nfs::Opaque(line));
    while (*reinterpret_cast<const volatile AliasHalf*>(source) != 0u) {
        const unsigned char lowByte =
            *reinterpret_cast<const volatile unsigned char*>(source);
        *reinterpret_cast<volatile unsigned char*>(destination) = lowByte;
        source += 2u;
        ++destination;
    }
    *reinterpret_cast<volatile unsigned char*>(destination) = 0u;
    for (unsigned index = 0; index != 8u; ++index) {
        if (Device(index)->enabled != 0u) {
            DiagnosticPrintCallback* const callback = Device(index)->callback;
            if (callback != nullptr) {
                callback(channel, line);
            }
        }
    }
}

}  // namespace nfs::input
