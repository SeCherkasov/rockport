#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashStringLower(const char* text);
}  // namespace nfs
namespace nfs::frontend {
const char* PackageName_7a1e70();
}  // namespace nfs::frontend
namespace nfs::str {
char* Concat(char* dst, const char* head, const char* tail);
}  // namespace nfs::str



// Bodies of EA library unit 03 that have no file of their own yet.

namespace nfs::attrib {
// 0x007A8F20, 157 bytes. Builds the name "<argument><suffix>" in a 0x40-byte
// frame buffer (bStrCpy 0x00460C70, then bStrCat 0x00460ED0 with the
// buffer as both destination and head, the suffix from 0x007A1E70 -- all
// cdecl), hashes it lower-case (0x004549B0, cdecl) and binds a 0x14-byte
// frontend instance to that key (0x0051E1A0, thiscall, `ret 0xc`, two
// zero words). The instance is released either way (0x0045A430); the
// answer is the key when the collection word +0x4 was bound, else the
// fallback 0xF907E767. Frame: instance at E-0x60, buffer E-0x4C..E-0xC.
// Cdecl, one word, bare `ret`; FuncInfo 0x008E6AD4.
using Copy7a8f20Fn = char*(char* dst, const char* src);
using Suffix7a8f20Fn = const char*();
using Cat7a8f20Fn = char*(char* dst, const char* head, const char* tail);
using Key7a8f20Fn = unsigned(const char* text);

unsigned FindKey_7a8f20(const char* name) {
    CollectionHandle instance;
    char buffer[0x40];
    ::nfs::CodeAt<Copy7a8f20Fn>(0x00460c70u)(buffer, name);
    const char* const suffix = ::nfs::Named<Suffix7a8f20Fn>(&::nfs::frontend::PackageName_7a1e70)();
    ::nfs::Named<Cat7a8f20Fn>(&::nfs::str::Concat)(buffer, buffer, suffix);
    const unsigned key = ::nfs::Named<Key7a8f20Fn>(&::nfs::HashStringLower)(buffer);
    CollectionHandle::BindFrontend(&instance, key);
    const bool bound = instance.collection != nullptr;
    instance.Release();
    return bound ? key : 0xf907e767u;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007a8f20, nfs::attrib::FindKey_7a8f20);
NFS_DIAGNOSTIC_CODE(0x007a8f20, nfs::attrib::FindKey_7a8f20);
