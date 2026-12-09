#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// FindString, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0057ADF0, 39 bytes. Hashes the format 0x8A0DAC with the argument and
// the word at +0xC (0x573140, cdecl, three words), then finds that string
// in the package at +0x14 (0x5251E0, cdecl, two words); one `add
// esp,0x14` clears both. The found node is left in eax and answered.
// Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL FindString_57adf0(void* self, unsigned value) {
    using HashFn = unsigned(const char* format, unsigned first,
                            unsigned second);
    const unsigned key = ::nfs::CodeAt<HashFn>(0x00573140u)(
        reinterpret_cast<const char*>(NFS_AT(numberedNameFormat)), value,
        At<unsigned>(self, 0xc));
    return FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x14)), key, FEObjectKind::Text);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057adf0, nfs::frontend::FindString_57adf0);
NFS_DIAGNOSTIC_CODE(0x0057adf0, nfs::frontend::FindString_57adf0);
