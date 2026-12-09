#include "platform/threads.h"
#include "game/string/formatting/formatter.h"
#include <stdarg.h>

#include "core/hook.h"
#include "core/original.h"




// The debug print of the sound engine of unit 29 (unassigned_29.obj),
// placed by its neighbours in the image: 0x00866160..0x00866A30 are
// audio/soundengine.cpp and audio/soundengine3.cpp, and 0x008663E0..
// 0x00866430 the ADPCM ladders of audio/adpcmladder*.cpp. It has no
// caller and no reference left in the image.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007C9B40 -- FormatToBuffer_7c9b40 (msvc, the CRT vsprintf): cdecl,
// buffer, format, the argument cursor.
using Format866c60Fn = int(char* buffer, const char* format, va_list args);

// KERNEL32!OutputDebugStringA, import slot 0x00890190: stdcall, one word.
using DebugString866c60Fn = void NFS_STDCALL(const char* text);

}  // namespace

// 0x00866C60, 82 bytes. Formats the arguments after `format` into a
// 0x1000-byte stack buffer with 0x007C9B40 and hands the buffer to
// OutputDebugStringA; answers 0 (`xor eax,eax` before the cookie check).
// The frame is taken with `_alloca_probe` (0x007C94B0) and guarded by the
// cookie at 0x00906980 (checked by 0x007D6CB0); neither changes what the
// body does, and GCC probes its own frame. Cdecl, varargs, bare `ret`.
int DebugPrint_866c60(const char* format, ...) {
    char buffer[0x1000];
    va_list args;
    va_start(args, format);
    ::nfs::str::format::PrintfFormatter::FormatBuffer(buffer, format, args);
    va_end(args);
    ::nfs::platform::WriteDebuggerText(buffer);
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00866c60, nfs::audio::DebugPrint_866c60);
NFS_DIAGNOSTIC_CODE(0x00866c60, nfs::audio::DebugPrint_866c60);
