#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// A 0x4C-byte record of a wide name, a word and two flags; the one caller
// is Init_526660 (frontend/fehelpers4.cpp).

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F5FE3: cdecl, one word. The length of a wide string in characters
// (null gives 0).
using Length7f3d3fFn = unsigned(const void* text);

// 0x007F3D3F, 76 bytes. Constructor: the first 0x42 bytes are cleared
// (`rep stosd` of sixteen words, then one `stosw`), the wide name copied
// in without its terminator (length 0x007F5FE3, twice that in bytes,
// `rep movsd` then `rep movsb`), the second word stored at +0x44 and the
// low bytes of the third and fourth at +0x48 and +0x49. thiscall, four
// stack words, `ret 0x10`, `this` back in eax.
void* NFS_THISCALL Construct_7f3d3f(void* self, const void* name,
                                    unsigned word, unsigned first,
                                    unsigned second) {
    ::nfs::FillWords(self, 0u, 0x10u);
    At<unsigned short>(self, 0x40) = 0;
    const unsigned length =
        ::nfs::CodeAt<Length7f3d3fFn>(0x007f5fe3u)(name);
    ::nfs::CopyBlock(self, name, length * 2u);
    At<unsigned>(self, 0x44) = word;
    At<unsigned char>(self, 0x48) = static_cast<unsigned char>(first);
    At<unsigned char>(self, 0x49) = static_cast<unsigned char>(second);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007f3d3f, nfs::frontend::Construct_7f3d3f);
NFS_DIAGNOSTIC_CODE(0x007f3d3f, nfs::frontend::Construct_7f3d3f);
