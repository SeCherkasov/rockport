#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original.h"
#include "game/runtime/exceptions/cxx_exception_record.h"
#include "game/runtime/exceptions/exception_object.h"

#include "game/string/game_string.h"

// basic_string's _Xlen and _Xran as MSVC 7.1 laid them down: build a string
// over a literal, construct the exception from it and throw. Same shape as
// stl/xlen.h, but these reach the string constructor 0x00433D70 and the
// exception constructors 0x00432DB0 / 0x00432E00 by call.
//
// The original's SEH frame is not reproduced: it only destroys the string
// while a throw unwinds past this frame (the same choice xlen.h made). The
// `ecx` both bodies park in their frame is never used.

namespace nfs::stl {

namespace {

// The string is 0x1C bytes and the exception 0x28, as the original's frame
// lays them out (ebp-0x50 and ebp-0x34 below the SEH record).
template <runtime::MessageExceptionKind Kind>
[[noreturn]] inline __attribute__((always_inline)) void Throw_7e7c60() {
    alignas(str::GameString) unsigned char message[sizeof(str::GameString)];
    const unsigned text = Kind == runtime::MessageExceptionKind::LengthError
        ? NFS_AT(rdata_008BF27C) : NFS_AT(rdata_008BF2A4);
    str::GameString::Construct(message, reinterpret_cast<const char*>(text));
    alignas(runtime::MessageException) unsigned char failure[sizeof(runtime::MessageException)];
    auto* const exception = runtime::MessageException::Construct(
        failure, reinterpret_cast<const str::GameString*>(message), Kind);
    if constexpr (Kind == runtime::MessageExceptionKind::LengthError) {
        runtime::RaiseCxxException(
            exception, runtime::MessageException::LengthErrorThrowInfo());
    } else {
        static_assert(Kind == runtime::MessageExceptionKind::OutOfRange);
        runtime::RaiseCxxException(
            exception, runtime::MessageException::OutOfRangeThrowInfo());
    }
    __builtin_unreachable();
}

}  // namespace

// 0x007E7C60, 90 bytes. _Xlen: length_error("string too long", 0x008BF27C)
// thrown with the throw-info 0x008C9CA8. Thiscall, never returns.
[[noreturn]] void NFS_THISCALL ThrowTooLong_7e7c60(void* /*self*/) {
    Throw_7e7c60<runtime::MessageExceptionKind::LengthError>();
}

// 0x007E7CC0, 90 bytes. _Xran: out_of_range("invalid string position",
// 0x008BF2A4) thrown with the throw-info 0x008C9F78. Thiscall, never
// returns.
[[noreturn]] void NFS_THISCALL ThrowBadPosition_7e7cc0(void* /*self*/) {
    Throw_7e7c60<runtime::MessageExceptionKind::OutOfRange>();
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007E7C60, nfs::stl::ThrowTooLong_7e7c60);
NFS_DIAGNOSTIC_CODE(0x007E7C60, nfs::stl::ThrowTooLong_7e7c60);
NFS_BIND_CODE(0x007E7CC0, nfs::stl::ThrowBadPosition_7e7cc0);
NFS_DIAGNOSTIC_CODE(0x007E7CC0, nfs::stl::ThrowBadPosition_7e7cc0);
