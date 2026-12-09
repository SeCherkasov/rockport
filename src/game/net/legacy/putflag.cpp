#include "game/net/accounts/persona_record_cache.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::net {
}  // namespace nfs::net



// PutFlag, EA library unit 01.

namespace nfs::net {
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

// 0x00799CF0, 99 bytes. When [[0x0091CF90]+0x19C] is at least 2 (signed,
// `jl` skips): allocates the 0x84-byte text at +0x230 on first use
// (0x00465A70 with flags 8, first byte zeroed), puts the flag as 0/1 under
// the name at 0x008B6CB4 (0x0083A980, cdecl, four words) and posts the
// text (0x007970B0, thiscall, no words). The skip path leaves the settings
// pointer in eax, so no caller reads an answer. Thiscall, `ret 0x4`.
using Put799cf0AllocFn = void*(unsigned size, unsigned flags);
using Put799cf0PostFn = void NFS_THISCALL(void* self);

void NFS_THISCALL PutFlag_799cf0(void* self, unsigned char flag) {
    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) < 2) {
        return;
    }
    if (At<char*>(self, 0x230) == nullptr) {
        char* const text = static_cast<char*>(
            ::nfs::Named<Put799cf0AllocFn>(&::nfs::memory::HeapAlloc)(0x84u, 8u));
        At<char*>(self, 0x230) = text;
        text[0] = 0;
    }
    ::nfs::net::ParameterTextEditor::PutInteger(
        At<char*>(self, 0x230), 0x80,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B6CAC, 0x8)), flag != 0 ? 1 : 0);
    ::nfs::net::PersonaRecordCache::PostStatusText(static_cast<::nfs::net::PersonaRecordCache::Storage*>(self));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00799cf0, nfs::net::PutFlag_799cf0);
NFS_DIAGNOSTIC_CODE(0x00799cf0, nfs::net::PutFlag_799cf0);
