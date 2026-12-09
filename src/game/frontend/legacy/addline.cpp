#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// AddLine, zFe2.obj.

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

// 0x005961D0, 224 bytes. Adds a two-column line: group "LINE<n>_GROUP"
// (n = count +0xC) of package +0x14 gets script 0x1744B3 with 1 (0x573140,
// 0x524920); a 0x54-byte block (0x652ad0) is built by 0x594f00 from the
// strings "COLUMN1_DATA<n>" and "COLUMN3_DATA<n>" (0x5251e0) and both
// arguments, and linked by its word +0x4 at the tail of the ring +0x4 (a
// failed allocation links null, as the original does); the count +0xC
// grows. Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL AddLine_5961d0(void* self, unsigned first,
                                 unsigned second) {
    using HashFn = unsigned(const char*, ...);
    using AllocateFn = void*(unsigned);
    using BuildFn = unsigned char* NFS_THISCALL(void*, void*, void*,
                                                unsigned, unsigned);
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x14)), ::nfs::Named<HashFn>(&::nfs::str::HashFormatted)(ImageText(NFS_AT(rdata_008A0EFC)),
                                    At<int>(self, 0xc)), 0x001744b3u, 1);
    void* const block = ::nfs::memory::runtime::Allocate(0x54);
    unsigned char* node = nullptr;
    if (block != nullptr) {
        void* const left = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x14)),
            ::nfs::Named<HashFn>(&::nfs::str::HashFormatted)(ImageText(NFS_AT(numberedNameFormat)),
                                        ImageText(NFS_AT(rdata_008A1C94)),
                                        At<int>(self, 0xc)), FEObjectKind::Text);
        void* const right = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x14)),
            ::nfs::Named<HashFn>(&::nfs::str::HashFormatted)(ImageText(NFS_AT(numberedNameFormat)),
                                        ImageText(NFS_AT(rdata_008A1C84)),
                                        At<int>(self, 0xc)), FEObjectKind::Text);
        unsigned char* const line = ::nfs::CodeAt<BuildFn>(0x00594f00u)(
            block, left, right, first, second);
        if (line != nullptr) {
            node = line + 4;
        }
    }
    node = ::nfs::Opaque(node);
    unsigned char* const ring = static_cast<unsigned char*>(self) + 0x4;
    unsigned char* const last = At<unsigned char*>(self, 0x8);
    At<unsigned char*>(last, 0x0) = node;
    At<unsigned char*>(ring, 0x4) = node;
    At<unsigned char*>(node, 0x0) = ring;
    At<unsigned char*>(node, 0x4) = last;
    At<int>(self, 0xc) = At<int>(self, 0xc) + 1;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005963A0, 224 bytes. The same as 0x5961D0 with the line built by
// 0x5950f0 instead of 0x594f00. Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL AddLine_5963a0(void* self, unsigned first,
                                 unsigned second) {
    using HashFn = unsigned(const char*, ...);
    using AllocateFn = void*(unsigned);
    using BuildFn = unsigned char* NFS_THISCALL(void*, void*, void*,
                                                unsigned, unsigned);
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x14)), ::nfs::Named<HashFn>(&::nfs::str::HashFormatted)(ImageText(NFS_AT(rdata_008A0EFC)),
                                    At<int>(self, 0xc)), 0x001744b3u, 1);
    void* const block = ::nfs::memory::runtime::Allocate(0x54);
    unsigned char* node = nullptr;
    if (block != nullptr) {
        void* const left = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x14)),
            ::nfs::Named<HashFn>(&::nfs::str::HashFormatted)(ImageText(NFS_AT(numberedNameFormat)),
                                        ImageText(NFS_AT(rdata_008A1C94)),
                                        At<int>(self, 0xc)), FEObjectKind::Text);
        void* const right = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x14)),
            ::nfs::Named<HashFn>(&::nfs::str::HashFormatted)(ImageText(NFS_AT(numberedNameFormat)),
                                        ImageText(NFS_AT(rdata_008A1C84)),
                                        At<int>(self, 0xc)), FEObjectKind::Text);
        unsigned char* const line = ::nfs::CodeAt<BuildFn>(0x005950f0u)(
            block, left, right, first, second);
        if (line != nullptr) {
            node = line + 4;
        }
    }
    node = ::nfs::Opaque(node);
    unsigned char* const ring = static_cast<unsigned char*>(self) + 0x4;
    unsigned char* const last = At<unsigned char*>(self, 0x8);
    At<unsigned char*>(last, 0x0) = node;
    At<unsigned char*>(ring, 0x4) = node;
    At<unsigned char*>(node, 0x0) = ring;
    At<unsigned char*>(node, 0x4) = last;
    At<int>(self, 0xc) = At<int>(self, 0xc) + 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005961d0, nfs::frontend::AddLine_5961d0);
NFS_DIAGNOSTIC_CODE(0x005961d0, nfs::frontend::AddLine_5961d0);
NFS_BIND_CODE(0x005963a0, nfs::frontend::AddLine_5963a0);
NFS_DIAGNOSTIC_CODE(0x005963a0, nfs::frontend::AddLine_5963a0);
