#include "core/original_data/shared/text_tokens.h"
#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory
namespace nfs::str {
int ToLong(const char* text);
}  // namespace nfs::str



namespace nfs::init {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// 0x00652AD0: cdecl, one stack word, answers the block.
// 0x00460CA0 bStrNCpy: cdecl, three stack words.
using StrNCpy627c40Fn = char*(char* to, const char* from, int size);
// 0x00460C50 bStrLen: cdecl, one stack word.
using StrLen627c40Fn = int(const char* text);
// 0x00460F80 bStrToLong: cdecl, one stack word.
using StrToLong627c40Fn = int(const char* text);
// 0x004647E0 bSNPrintf: cdecl, variadic.
using SNPrintf627c40Fn = int(char* to, int size, const char* format, ...);

}  // namespace

// 0x00627C40, 113 bytes. When byte 0x009203BC is set, copies the text
// into a fresh block of `size` bytes (never freed, as in the original),
// finds the run of decimal digits that ends it and, when there is one,
// cuts it off and prints "<prefix><number + 1>" back into the text with
// format 0x008A0DAC. cdecl, bare ret.
void Bump_627c40(char* text, int size) {
    if (Global<unsigned char>(NFS_AT(bss_009203BC)) == 0) {
        return;
    }
    char* const copy =
        static_cast<char*>(::nfs::memory::runtime::Allocate(static_cast<unsigned>(size)));
    ::nfs::CodeAt<StrNCpy627c40Fn>(0x00460ca0u)(copy, text, size);
    char* cursor =
        copy + ::nfs::CodeAt<StrLen627c40Fn>(0x00460c50u)(copy) - 1;
    while (cursor != copy) {
        const signed char c = *cursor;
        if (c < '0' || c > '9') {
            break;
        }
        --cursor;
    }
    ++cursor;
    const signed char first = *cursor;
    if (first < '0' || first > '9') {
        return;
    }
    const int number = ::nfs::Named<StrToLong627c40Fn>(&::nfs::str::ToLong)(cursor);
    *cursor = 0;
    ::nfs::Named<SNPrintf627c40Fn>(&::nfs::memory::Format_4647e0)(
        text, size, reinterpret_cast<const char*>(NFS_AT(numberedNameFormat)), copy,
        number + 1);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00627c40, nfs::init::Bump_627c40);
NFS_DIAGNOSTIC_CODE(0x00627c40, nfs::init::Bump_627c40);
