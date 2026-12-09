#include "core/hook.h"
#include "game/string/formatting/formatter.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/attrib/original_data/objects.h"



// The prefix the attribute system's debug print puts in front of each line:
// three words of the instance written out as hex, then the file name, a
// number and a tag the caller hands in.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// "AttribSys.pc" at 0x00893C88 and the format
// "%s\%s\%s\%s\%d\%s\[]:" at 0x00893C70, the image's own literals.
constexpr auto kFileName = NFS_DATA_LOCATION(rdata_00893C88);
constexpr auto kFormat = NFS_DATA_LOCATION(rdata_00893C70);

// Each of the three hex fields is a 0x14-byte slot of the original's frame
// (0x0C, 0x20 and 0x34 above the saved registers); 0x00452A60 fills nine
// bytes of it, eight digits and the terminator.
constexpr unsigned kHexSize = 0x14;

}  // namespace

// 0x00452A60, already replaced
// (attrib/attribhashmapcountsearchcachelines.cpp): eight hex digits of
// the word at esi written to eax, bare `ret`, answer unused. It writes ecx
// before reading it, so the thunk's target may travel there.
NFS_PASS_EAX_ESI_CDECL_R(void, WriteHexWord_452a60,
                         ([[maybe_unused]] char* result,
                          [[maybe_unused]] const void* source),
                         0x00452a60u)

namespace {

// 0x007C6100, the game's variadic formatter; the caller cleans 0x20 bytes.

// 0x00454A70, 185 bytes. The instance arrives in ebx (`mov edi,[ebx+0x4]` is
// its first read, 0x00454A75; both callers 0x00454B30 and 0x00454B90 load ebx
// from their frame before the call). Stack words: the number (%d), the tag
// (%s) and the destination; the answer of the formatter is the answer, which
// 0x00454B5A reads. Cdecl, bare `ret`.
//
// 0x00454A75..0x00454A9B: the word the pointer at +0x14 of the part at +0x4
//   points to, zero when either link is null.
// 0x00454AA8..0x00454ABD: the word at +0x20 of the same part, zero without it.
// 0x00454ACA..0x00454AE2: the first word of the block at +0x8, zero when the
//   block is null, and zero when bit 4 of its byte +0xB is clear and its word
//   +0x4 points back at itself.
int PrintPrefix_454a70Body(void* instance, int number, const char* tag,
                           char* result) {
    char first[kHexSize];
    char second[kHexSize];
    char third[kHexSize];
    unsigned word;

    void* const part = At<void*>(instance, 0x4);
    if (part != nullptr) {
        void* const link = At<void*>(part, 0x14);
        word = link != nullptr ? At<unsigned>(link, 0x0) : 0u;
    } else {
        word = 0;
    }
    WriteHexWord_452a60(first, &word);

    word = part != nullptr ? At<unsigned>(part, 0x20) : 0u;
    WriteHexWord_452a60(second, &word);

    void* const block = At<void*>(instance, 0x8);
    if (block == nullptr) {
        word = 0;
    } else if ((At<unsigned char>(block, 0xb) & 0x10u) != 0 ||
               At<void*>(block, 0x4) != block) {
        word = At<unsigned>(block, 0x0);
    } else {
        word = 0;
    }
    WriteHexWord_452a60(third, &word);

    return ::nfs::str::format::PrintfFormatter::PrintBuffer(
        result, Literal(NFS_LOCATION_ADDRESS(kFormat)), Literal(NFS_LOCATION_ADDRESS(kFileName)), first, second, third,
        number, tag);
}

}  // namespace

NFS_TAKE_EBX_CDECL_R(3, int, PrintPrefix_454a70,
                     ([[maybe_unused]] int number,
                      [[maybe_unused]] const char* tag,
                      [[maybe_unused]] char* result),
                     PrintPrefix_454a70Body)

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00454a70, nfs::attrib::PrintPrefix_454a70);
NFS_DIAGNOSTIC_CODE(0x00454a70, nfs::attrib::PrintPrefix_454a70);
