#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// 0x007904A0 -- build the "key\value\" advertisement string that describes the
// session this object stands for, and hand the object back to the caller.
//
// thiscall, `ret 0x10`: four stack arguments. The second of them is never read
// by the body -- not once in the 164 instructions -- and it is kept in the
// signature only because the `ret` operand says it is there. Dropping it would
// move every argument after it by four bytes.
//
// It answers in eax, and the answer is `this`: the epilogue is `mov eax,ebx`
// with ebx holding the incoming ecx. The only caller, 0x0079D830, does
// `mov esi,eax; test esi,esi` straight after the `call`, so a `void`
// replacement would leave our own leftover in eax and the caller would branch
// on it. This is the case `make retval` exists for.
//
// -- what is written into the object --------------------------------------
//
//   +0x08  the first word of the session record (argument three)
//   +0x0C  a 16-byte name, copied from argument one with bStrNCpy, or a lone
//          terminator when argument one is null
//   +0x20  a fresh heap block holding the finished string (set last)
//   +0x24  a deadline, computed below
//
// +0x20 and +0x24 are cleared at the top before anything can fail, so a body
// that leaves early still leaves the object in a defined state. Nothing here
// leaves early, but the order is the original's and is kept.
//
// -- the deadline ----------------------------------------------------------
//
// The original computes it entirely on the x87 stack and only then narrows:
//
//   fild  ds:0x00925B14      a signed 32-bit counter (a tick count)
//   fmul  ds:0x00890984      0.00025f   -- ticks to seconds, 4000 per second
//   fadd  [ebp+0x14]         argument four, a float: the lifetime in seconds
//   fmul  ds:0x00893718      4000.0f    -- back to ticks
//   fadd  ds:0x008933D4      0.5f       -- round-to-nearest before truncation
//   call  0x007C4B80         _ftol      -- truncate toward zero
//
// Every intermediate stays 80 bits wide: there is no `fst` to a dword slot
// anywhere in the chain, so the original narrows exactly once, at the very end.
// That is why the whole chain is written here in `long double` and the only
// narrowing is the final `static_cast<int>`. Writing it in `float` would round
// four times instead of once and could shift the deadline by a tick.
//
// The three constants are read from their addresses rather than spelled as
// literals so that `make consts` still sees the original's addresses in our
// code; the counter at 0x00925B14 is live and must be read, not folded.
//
// _ftol truncates toward zero, which is what a C++ cast from a floating type to
// `int` is defined to do, so the cast is the call and no `CodeAt` is needed.
//
// -- the string -----------------------------------------------------------
//
// A 1024-byte buffer is cleared and then appended to, thirteen times, by two
// helpers that share one shape -- (buffer, size, key, value), cdecl, `ret`:
//
//   0x0083A980  the value is a number
//   0x0083C880  the value is a string
//
// MSVC clears the arguments of four calls at a time (`add esp,0x40` after the
// fourth, twice, and `add esp,0x20` at the tail); the grouping is bookkeeping,
// not structure, and every call is an independent cdecl call.
//
// The session record supplies three of the thirteen: its first word (GAMEID),
// the name at +0x28 (GAMENAME) and the count at +0x24 (NUMPLYS). The other ten
// come from a settings block reached as `*(void**)0x0091CF90 + 0x134`:
//
//   +0x0D  byte, reported as 0 or 1   RANKED
//   +0x0E  byte, reported as-is       NOS
//   +0x0F  byte, reported as 0 or 1   COLLON
//   +0x11  a string in place          PASSWORD
//   +0x2B  byte, reported as 0 or 1   CCLASS
//   +0x34  word                       GAMEMODE
//   +0x3F  byte, reported as-is       PRIV
//   +0x58  word                       EVHASH
//   +0x5C  byte, reported as-is       NUMLAPS
//   +0x5D  byte, reported as-is       TRKDIR
//
// The difference between "as 0 or 1" and "as-is" is in the original and is
// kept: three fields go through `test`/`setne` and reach the helper as a
// canonical flag, the rest are zero-extended bytes. Folding the two together
// would change what a byte of 2 advertises.
//
// The key for +0x0E is the literal "NOS" at 0x008953C4, which the string index
// does not list because it is shared with other code.
//
// -- the tail --------------------------------------------------------------
//
// bStrLen, one more byte for the terminator, the allocator thunk 0x00652AD0,
// then bStrCpy into it. The object's +0x20 is set from eax *before* the copy
// runs, exactly as the original does; the block is live either way, but the
// order is what the original commits to.
//
// The buffer is cleared with `rep stosl` written as the instruction, because at
// -O3 a loop or an initialiser becomes a `memset` call and the original makes
// no call there. The original clears one byte, then 255 words, a word and a
// byte -- an odd shape that MSVC produced from the aligned frame; the range
// covered is the same 1024 bytes as a flat 256-word fill from the start.
//
// The `and esp,0xFFFFFFF8` in the prologue aligns that buffer and is a frame
// detail, not behaviour.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline char* Offset(void* base, unsigned offset) {
    return reinterpret_cast<char*>(static_cast<unsigned char*>(base) + offset);
}

// `rep stos` over whole words, written as the instruction the original uses.
inline void ZeroWords(void* destination, unsigned words) {
    void* to = destination;
    unsigned count = words;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(count), "+a"(value)
                         :
                         : "memory");
}

// 0x0083A980 -- (buffer, size, key, number), cdecl, `ret`. Answer discarded.
inline void AppendNumber(char* buffer, unsigned size, const char* key,
                         unsigned value) {
    ::nfs::net::ParameterTextEditor::PutInteger(
        buffer, __builtin_bit_cast(int, size), key, __builtin_bit_cast(int, value));
}

// 0x0083C880 -- (buffer, size, key, string), cdecl, `ret`. Answer discarded.
inline void AppendString(char* buffer, unsigned size, const char* key,
                         const char* value) {
    ::nfs::net::PutEscapedParameter(
        buffer, __builtin_bit_cast(int, static_cast<unsigned>(size)), key, value);
}

inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

void* NFS_THISCALL BuildGameInfoString_7904a0(void* self, const char* name,
                                              unsigned unused,
                                              void* session, float lifetime) {
    static_cast<void>(unused);

    ::nfs::StoreWord<unsigned>(self, 0x20, 0);
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x08) = At<unsigned>(session, 0x00);

    if (name != nullptr) {
        ::nfs::str::CopyN(
            Offset(self, 0x0c), name, 0x10);
    } else {
        At<char>(self, 0x0c) = 0;
    }

    // One narrowing, at the end, exactly where the original's _ftol is.
    long double deadline =
        static_cast<long double>(NFS_OBJ(publishedWallClockTicks)) *
        NFS_OBJ(sharedQuarterMillisecond);
    deadline = deadline + lifetime;
    deadline = deadline * NFS_OBJ(sharedFloat4000);
    deadline = deadline + NFS_OBJ(sharedGeneralHalf);
    At<int>(self, 0x24) = static_cast<int>(deadline);

    void* settings =
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;

    char text[1024];
    ZeroWords(text, 256);

    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_008B6CAC)), At<unsigned>(session, 0x00));
    AppendString(text, 0x400, Literal(NFS_AT_INT(rdata_008A2784)), Offset(session, 0x28));
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E9E0)),
                 At<unsigned>(settings, 0x34));
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E9D8)),
                 At<unsigned char>(settings, 0x0d) != 0 ? 1u : 0u);
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E9D0)), At<unsigned>(session, 0x24));
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E9C8)),
                 At<unsigned char>(settings, 0x0f) != 0 ? 1u : 0u);
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E9C0)),
                 At<unsigned char>(settings, 0x2b) != 0 ? 1u : 0u);
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(nosFieldToken)),
                 At<unsigned char>(settings, 0x0e));
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E9A8)),
                 At<unsigned char>(settings, 0x5c));
    AppendString(text, 0x400, Literal(NFS_AT_INT(rdata_0089E994)), Offset(settings, 0x11));
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E98C)),
                 At<unsigned char>(settings, 0x3f));
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E9B8)),
                 At<unsigned>(settings, 0x58));
    AppendNumber(text, 0x400, Literal(NFS_AT_INT(rdata_0089E9B0)),
                 At<unsigned char>(settings, 0x5d));

    const unsigned length =
        ::nfs::str::Length(text);
    char* block = static_cast<char*>(::nfs::memory::runtime::Allocate(length + 1));
    At<char*>(self, 0x20) = block;
    ::nfs::str::Copy(block, text);

    return self;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007904a0, nfs::net::BuildGameInfoString_7904a0);
NFS_DIAGNOSTIC_CODE(0x007904a0, nfs::net::BuildGameInfoString_7904a0);
