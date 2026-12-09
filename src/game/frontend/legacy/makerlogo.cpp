#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}  // namespace nfs::render
namespace nfs::str {
int Compare(const char* left, const char* right);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep31 {
const char* NFS_THISCALL ManufacturerName_581790(void* self);
}  // namespace nfs::sweep31



// MakerLogo, zFe2.obj.

namespace nfs::frontend {
namespace {
inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x00591330, 113 bytes. Manufacturer logo hash of the car:
// "CARSELECT_MANUFACTURER_<maker>" (0x581790, 0x515e20, 0x80 bytes) hashed
// upper-case (0x5af1c0) when the maker is not empty and the hash has a
// texture (0x503400 with 0, 0); otherwise the hash of "GENERIC_LOGO_128".
// Ecx is handed to 0x581790 untouched: thiscall, no stack words, bare ret.
unsigned NFS_THISCALL MakerLogo_591330(void* self) {
    using MakerFn = const char* NFS_THISCALL(void*);
    using CompareFn = int(const char*, const char*);
    using FormatFn = int(char*, unsigned, const char*, ...);
    using HashFn = unsigned(const char*);
    using TextureFn = void*(unsigned, int, int);
    const char* const maker = ::nfs::Named<MakerFn>(&::nfs::sweep31::ManufacturerName_581790)(self);
    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(maker, ImageText(NFS_AT(sharedZeroSentinel))) != 0) {
        char text[0x80];
        ::nfs::CodeAt<FormatFn>(0x00515e20u)(text, 0x80, ImageText(NFS_AT(rdata_008A1878)),
                                      maker);
        const unsigned hash = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);
        if (::nfs::Named<TextureFn>(&::nfs::render::GetTextureInfo_503400)(hash, 0, 0) != nullptr) {
            return hash;
        }
    }
    return ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(ImageText(NFS_AT(rdata_008A1864)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00591330, nfs::frontend::MakerLogo_591330);
NFS_DIAGNOSTIC_CODE(0x00591330, nfs::frontend::MakerLogo_591330);
