#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::str {
}  // namespace nfs::str



// SetCaption, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0056ab30, 104 bytes. Stores a caption: allocates a 0x100-byte buffer
// at +0x30 from the general heap on first use, copies the text into it
// (bStrNCpy, 0x100), then prints it into +0x10 under key 0x1e2640fa, or
// sets the language hash +0x3c there when the buffer is null. Thiscall,
// ret 0x4.
void NFS_THISCALL SetCaption_56ab30(void* self, const char* text) {
    using HeapAllocFn = void*(unsigned, unsigned);
    using CopyNFn = char*(char*, const char*, int);
    using PrintFn = int (void*, unsigned, const char*, ...);
    if (At<void*>(self, 0x30) == nullptr) {
        ::nfs::StoreWord<void*>(self, 0x30,
            ::nfs::Named<HeapAllocFn>(&::nfs::memory::HeapAlloc)(0x100, 0));
    }
    ::nfs::CodeAt<CopyNFn>(0x00460ca0u)(At<char*>(self, 0x30), text, 0x100);
    const char* const caption = At<const char*>(self, 0x30);
    if (caption == nullptr) {
        ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10), 0x1e2640fau,
                                       At<unsigned>(self, 0x3c));
        return;
    }
    ::nfs::frontend::FormatPackageText(At<void*>(self, 0x10), 0x1e2640fau,
                                 caption);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056ab30, nfs::frontend::SetCaption_56ab30);
NFS_DIAGNOSTIC_CODE(0x0056ab30, nfs::frontend::SetCaption_56ab30);
