#include "game/frontend/packages/fepackage.h"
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
char* Concat(char* dst, const char* head, const char* tail);
unsigned HashFormatted(const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// FindImage, zFe2.obj.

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

// 0x00573D10, 112 bytes. Image lookup for a numbered widget: the name
// argument is joined with "%d" (0x89d764) by bStrCat, formatted with the
// index +0x104 into a 0x20-byte buffer (0x515e20), hashed (0x5af1c0) and
// looked up in the package +0x10 (0x5251a0). A miss retries with the hash
// of "%s0" (0x8a0bb8) over the name (0x573140). Answers the image.
// Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL FindImage_573d10(void* self, const char* name) {
    using ConcatFn = char*(char*, const char*, const char*);
    using FormatFn = int(char*, unsigned, const char*, ...);
    using HashFn = unsigned(const char*);
    using HashFormattedFn = unsigned(const char*, ...);
    char pattern[0x20];
    char text[0x20];
    ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(pattern, name, ImageText(NFS_AT(rdata_0089D748, 0x1c)));
    ::nfs::CodeAt<FormatFn>(0x00515e20u)(text, 0x20, pattern,
                                  At<int>(self, 0x104));
    void* const package = At<void*>(self, 0x10);
    void* const image = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(package),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text), FEObjectKind::Image);
    if (image != nullptr) {
        return image;
    }
    const unsigned hash =
        ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(ImageText(NFS_AT(rdata_008A0BB8)), name);
    return FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x10)), hash, FEObjectKind::Image);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00573d10, nfs::frontend::FindImage_573d10);
NFS_DIAGNOSTIC_CODE(0x00573d10, nfs::frontend::FindImage_573d10);
