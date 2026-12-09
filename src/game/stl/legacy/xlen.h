#ifndef NFS_GAME_STL_XLEN_H
#define NFS_GAME_STL_XLEN_H

#include "core/original.h"
#include "game/runtime/exceptions/cxx_exception_record.h"
#include "game/runtime/exceptions/exception_object.h"
#include "game/stl/original_data/objects.h"
#include "game/string/game_string.h"

// std::_Xlen: build a std::length_error over a literal and throw it.
//
// The body lives here rather than beside its NFS_BIND_CODE list because the
// containers reach it by name from four other files, and a call by address
// would land on our own jump.

namespace nfs::stl {
namespace xlendetail {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace xlendetail

enum class LengthErrorContainer { Vector, Deque };

// Declared `[[noreturn]]` because the original is: 0x00434020 and its fifty-six
// twins end on `call 0x007C56B0` and have no epilogue at all -- _CxxThrowException
// raises and control leaves through the game's own SEH. Left as an ordinary
// function, GCC emitted a return path the original does not have, and every
// container that guards its length carried a branch whose other arm the original
// prunes: `make polarity` saw the guard on our side only, in thirty-two bodies.
template <LengthErrorContainer Container>
[[noreturn]] void ThrowLengthError() {
    constexpr bool isVector = Container == LengthErrorContainer::Vector;
    const unsigned text = isVector ? NFS_AT(rdata_0089290C) : NFS_AT(rdata_008B25C4);
    constexpr unsigned length = isVector ? 18 : 17;
    alignas(str::GameString) unsigned char message[sizeof(str::GameString)];
    // capacity: the small-string buffer holds fifteen and a terminator
    xlendetail::At<unsigned>(message, 0x18) = 0xfu;
    xlendetail::At<unsigned>(message, 0x14) = 0u;  // size
    xlendetail::At<unsigned char>(message, 0x04) = 0u;
    reinterpret_cast<str::GameString*>(message)->Assign(
        reinterpret_cast<const char*>(text), length);

    alignas(runtime::MessageException) unsigned char failure[sizeof(runtime::MessageException)];
    runtime::MessageException::Construct(failure,
        reinterpret_cast<const str::GameString*>(message),
        runtime::MessageExceptionKind::LengthError);
    ::nfs::runtime::RaiseCxxException(
        failure,
        runtime::MessageException::LengthErrorThrowInfo());
    // The native entry can return, but the length-error path never does.
    __builtin_unreachable();
}

// The one the vector family asks for, spelled once so that the call sites do
// not repeat the literal and its length.
[[noreturn]] inline void ThrowVectorTooLong() {
    ThrowLengthError<LengthErrorContainer::Vector>();
}

}  // namespace nfs::stl

#endif  // NFS_GAME_STL_XLEN_H
