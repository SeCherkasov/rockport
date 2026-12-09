#include "game/input/diagnostics/input_diagnostics.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// The debug print front of EA library unit 28 (next to net/lib28helpers.cpp,
// which holds 0x00862D36, the printer that calls through 0x0090D4E0). The
// four variadic wrappers hand their tail to the channel broadcasters
// 0x007F3863 (narrow) and 0x007F38C1 (wide), both cdecl with (channel,
// format, va_list) and no answer.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00862DB8, 19 bytes. Installs a new printer in 0x0090D4E0 and answers
// the one it replaces. Cdecl, bare `ret`.
void* SetPrinter_862db8(void* printer) {
    void* const previous = Global<void*>(NFS_AT(data_0090D4E0));
    Global<void*>(NFS_AT(data_0090D4E0)) = printer;
    return previous;
}

// 0x00862DCB, 23 bytes. Formats onto a channel through 0x007F3863:
// (channel, format, the address of the first variadic word). The wrapper
// leaves eax as the broadcaster leaves it, which is nothing. Cdecl,
// variadic, bare `ret`.
void PrintChannel_862dcb(int channel, const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    ::nfs::input::InputDiagnostics::Broadcast(channel, format, arguments);
    __builtin_va_end(arguments);
}

// 0x00862DE2, 22 bytes. As 0x00862DCB on channel 2 (`push 0x2`). Cdecl,
// variadic, bare `ret`.
void Print_862de2(const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    ::nfs::input::InputDiagnostics::Broadcast(2, format, arguments);
    __builtin_va_end(arguments);
}

// 0x00862DF8, 23 bytes. The wide twin of 0x00862DCB through 0x007F38C1.
// Cdecl, variadic, bare `ret`.
void PrintChannelWide_862df8(int channel, const wchar_t* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    ::nfs::input::InputDiagnostics::BroadcastWide(channel, format, arguments);
    __builtin_va_end(arguments);
}

// 0x00862E0F, 22 bytes. The wide twin of 0x00862DE2: channel 2 through
// 0x007F38C1. Cdecl, variadic, bare `ret`.
void PrintWide_862e0f(const wchar_t* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    ::nfs::input::InputDiagnostics::BroadcastWide(2, format, arguments);
    __builtin_va_end(arguments);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00862db8, nfs::net::SetPrinter_862db8);
NFS_DIAGNOSTIC_CODE(0x00862db8, nfs::net::SetPrinter_862db8);
NFS_BIND_CODE(0x00862dcb, nfs::net::PrintChannel_862dcb);
NFS_DIAGNOSTIC_CODE(0x00862dcb, nfs::net::PrintChannel_862dcb);
NFS_BIND_CODE(0x00862de2, nfs::net::Print_862de2);
NFS_DIAGNOSTIC_CODE(0x00862de2, nfs::net::Print_862de2);
NFS_BIND_CODE(0x00862df8, nfs::net::PrintChannelWide_862df8);
NFS_DIAGNOSTIC_CODE(0x00862df8, nfs::net::PrintChannelWide_862df8);
NFS_BIND_CODE(0x00862e0f, nfs::net::PrintWide_862e0f);
NFS_DIAGNOSTIC_CODE(0x00862e0f, nfs::net::PrintWide_862e0f);
