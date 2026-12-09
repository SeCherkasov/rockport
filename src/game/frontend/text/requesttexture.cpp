#include "game/file/archives/streamed_texture_bindings.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// RequestTexture, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00526A20, 133 bytes. MemoryCard::IsAutoSaveIconVisible (map name, the
// body agrees): true when +0x2D is set; else true when object
// "AUTOSAVE_ICON_GROUP" of "Autosave_Overlay.fng" runs the script hashed
// from "LEAVE" (+0x54, its +0x30; both hashes taken first, LEAVE first);
// else the answer of FEngIsScriptSet (0x00524A10, cdecl, three words) for
// the package, the group hash and the "APPEAR" hash (APPEAR hashed first).
// thiscall, no stack words, `ret`, answer in al.
using Hash526a20Fn = unsigned(const char* text);

// 0x0052C2C0, 123 bytes. Once the streaming pack 0x0089B128 is loaded
// (StreamedTextureBindings::HasPack 0x005033E0, cdecl): +0x4 set; the texture
// hash is CalcLanguageHash (0x0056E560, cdecl, two words) of 0x0089B168
// and +0xC when +0xC is set, else FEngHashString (0x00573140, cdecl,
// variadic) of 0x0089B154 and +0x18 when that is set, else FEHashUpper of
// 0x0089B148; it is stored at +0x14 and in a local whose address goes to
// 0x00508B10 (cdecl, five words) with 1, the callback 0x0052C2A0, the hash
// and +0x8; then +0x6 is set. thiscall, no stack words, `ret`.
using Language52c2c0Fn = unsigned(const char* prefix, const char* name);
using Format52c2c0Fn = unsigned(const char* format, ...);
using Request52c2c0Fn = void(unsigned* hashes, int count, void* callback,
                             unsigned hash, unsigned param);

void NFS_THISCALL RequestTexture_52c2c0(void* self) {
    if (::nfs::file::StreamedTextureBindings::HasPack(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B128))) == 0) {
        return;
    }
    At<unsigned char>(self, 0x4) = 1;
    unsigned hash;
    if (At<const char*>(self, 0xc) != nullptr) {
        hash = ::nfs::CodeAt<Language52c2c0Fn>(0x0056e560u)(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B168)),
            At<const char*>(self, 0xc));
    } else if (At<void*>(self, 0x18) != nullptr) {
        hash = ::nfs::Named<Format52c2c0Fn>(&::nfs::str::HashFormatted)(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B154)),
            At<void*>(self, 0x18));
    } else {
        hash = ::nfs::Named<Hash526a20Fn>(&::nfs::str::HashUpperUnsigned)(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B148)));
    }
    At<unsigned>(self, 0x14) = hash;
    unsigned local = hash;
    ::nfs::CodeAt<Request52c2c0Fn>(0x00508b10u)(
        &local, 1, CodeAddress<void*>(0x0052c2a0u), hash,
        At<unsigned>(self, 0x8));
    At<unsigned char>(self, 0x6) = 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052c2c0, nfs::frontend::RequestTexture_52c2c0);
NFS_DIAGNOSTIC_CODE(0x0052c2c0, nfs::frontend::RequestTexture_52c2c0);
