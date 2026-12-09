#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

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



// SecondaryLogo, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x00591240, 226 bytes. Secondary logo hash of the car: with a
// manufacturer name (0x581790, empty goes straight to the fallback) the
// front-end collection of key +0x4 is bound on the stack (0x51e1a0,
// released by 0x45a430) and "SECONDARY_LOGO_<name +0x18 of the layout>"
// (0x515e20, 0x80 bytes) hashed upper-case (0x5af1c0); a hash with a
// texture (0x503400 with 0, 0) is answered, otherwise the hash of
// "GENERIC_LOGO_256". Thiscall, no stack words, bare ret.
unsigned NFS_THISCALL SecondaryLogo_591240(void* self) {
    using MakerFn = const char* NFS_THISCALL(void*);
    using CompareFn = int(const char*, const char*);
    using BindFn = void* NFS_THISCALL(void*, unsigned, unsigned, void*);
    using FormatFn = int(char*, unsigned, const char*, ...);
    using HashFn = unsigned(const char*);
    using TextureFn = void*(unsigned, int, int);
    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(::nfs::Named<MakerFn>(&::nfs::sweep31::ManufacturerName_581790)(self),
                                       ImageText(NFS_AT(sharedZeroSentinel))) != 0) {
        alignas(4) unsigned char handle[0x14];
        CodeAt<BindFn>(0x0051e1a0u)(handle, At<unsigned>(self, 0x4), 0,
                                    nullptr);
        char text[0x80];
        ::nfs::CodeAt<FormatFn>(0x00515e20u)(
            text, 0x80, ImageText(NFS_AT(rdata_008A1850)),
            At<const char*>(At<void*>(handle, 0x8), 0x18));
        const unsigned hash = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);
        void* const texture = ::nfs::Named<TextureFn>(&::nfs::render::GetTextureInfo_503400)(hash, 0, 0);
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
        if (texture != nullptr) {
            return hash;
        }
    }
    return ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(ImageText(NFS_AT(rdata_008A183C)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00591240, nfs::frontend::SecondaryLogo_591240);
NFS_DIAGNOSTIC_CODE(0x00591240, nfs::frontend::SecondaryLogo_591240);
