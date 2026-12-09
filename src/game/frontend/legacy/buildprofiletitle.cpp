#include "game/attrib/profiles/user_profile.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// BuildProfileTitle, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005181A0, 72 bytes. Builds "<profile name> <suffix>" in the buffer at
// +0x5C: the name of the profile behind +0x10 of 0x0091CF90
// (0x0056DB00, thiscall) is copied (bStrCpy, 0x00460C70, cdecl), a space
// written at its end (bStrLen, 0x00460C50) and the text at 0x0089B6A8
// copied after it; the first 0x10 bytes go on to 0x0091C2B8
// (0x00461220, cdecl, three words). Thiscall, bare `ret`.
using Copy5181a0Fn = char*(char* destination, const char* source);
using Length5181a0Fn = int(const char* text);
using CopyN5181a0Fn = char*(char* destination, const char* source,
                            int count);

void NFS_THISCALL BuildProfileTitle_5181a0(void* self) {
    char* const text = static_cast<char*>(self) + 0x5c;
    const char* const name = attrib::UserProfile::Name(
        At<attrib::UserProfile*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10));
    ::nfs::CodeAt<Copy5181a0Fn>(0x00460c70u)(text, name);
    const int length = ::nfs::CodeAt<Length5181a0Fn>(0x00460c50u)(text);
    text[length] = ' ';
    ::nfs::CodeAt<Copy5181a0Fn>(0x00460c70u)(
        text + length + 1, reinterpret_cast<const char*>(NFS_AT(rdata_0089B6A8)));
    ::nfs::CodeAt<CopyN5181a0Fn>(0x00461220u)(
        reinterpret_cast<char*>(NFS_AT(bss_0091C2B8)), text, 0x10);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005181a0, nfs::frontend::BuildProfileTitle_5181a0);
NFS_DIAGNOSTIC_CODE(0x005181a0, nfs::frontend::BuildProfileTitle_5181a0);
