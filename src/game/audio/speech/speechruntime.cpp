#include "core/original_data/shared/shared_float_operands.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"



// Two callbacks Speech::Manager::Init (audio/speechmanagerinit.cpp) writes
// into the speech runtime's table: slot 0 formats a message, slot 2 answers
// the clock.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x006FF430, 24 bytes. Slot 0 formats the message into the 548-byte buffer
// at 0x00993CD8. The bounded formatter writes at most 547 characters here;
// its flush path rejects string-stream writes, so the last byte is terminated
// explicitly. Its formatted count is returned unchanged. cdecl, variadic.

int FormatMessage_6ff430(const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    constexpr unsigned kBufferSize =
        sizeof(((::nfs::copy::Bss_00993CD8*)nullptr)->text_prefix);
    char* const buffer = reinterpret_cast<char*>(NFS_AT(
        bss_00993CD8,
        __builtin_offsetof(::nfs::copy::Bss_00993CD8, text_prefix)));
    const int count = ::nfs::str::format::PrintfFormatter::FormatBounded(
        buffer, static_cast<int>(kBufferSize - 1u), format, arguments);
    buffer[kBufferSize - 1u] = '\0';
    __builtin_va_end(arguments);
    return count;
}

// 0x006FF5F0, 23 bytes. Slot 2: the real tick counter at 0x008F82F4
// (`fild`) times the float at 0x008910D0, kept rounded at 0x00992250
// (`fst`) and tail-jumped wide into the truncation 0x007C4B80, whose edx:eax
// is the answer. cdecl, no arguments, `ret` (the helper's).
long long Clock_6ff5f0() {
    const long double seconds = static_cast<long double>(
        NFS_OBJ(realTimeTicks)) * NFS_OBJ(sharedFloat16p666668);
    NFS_OBJ(bss_00992250) = static_cast<float>(seconds);
    return ::nfs::math::IntegerConversion::ToInt64(seconds);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff430, nfs::audio::FormatMessage_6ff430);
NFS_DIAGNOSTIC_CODE(0x006ff430, nfs::audio::FormatMessage_6ff430);
NFS_BIND_CODE(0x006ff5f0, nfs::audio::Clock_6ff5f0);
NFS_DIAGNOSTIC_CODE(0x006ff5f0, nfs::audio::Clock_6ff5f0);
