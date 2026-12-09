#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::shape4 {

// Twelve bytes holding two arguments and what the third points at
inline void* NFS_STDCALL AllocThreeFields(void* first, void* second,
                                          void** third) {
    unsigned* block = static_cast<unsigned*>(
        nfs::memory::PoolAlloc(0xcu, nullptr));
    if (block == nullptr) {
        return nullptr;
    }
    block[0] = reinterpret_cast<unsigned>(first);
    block[1] = reinterpret_cast<unsigned>(second);
    block[2] = reinterpret_cast<unsigned>(*third);
    return block;
}

// A pair is looked up in a global array of eight-byte entries and its second
// word is the answer. The search answers with a null on a miss, not with the
// end of the range, which is why the test is against zero.
template <auto Count, auto Base>
void* LookupPair(void* key) {
    if (key == nullptr) {
        return nullptr;
    }
    unsigned count = *reinterpret_cast<unsigned*>(Count.Address());
    unsigned char* base = *reinterpret_cast<unsigned char**>(Base.Address());
    void** hit = ::nfs::CodeAt<void**(void*, void*, void*)>(0x005d51f0u)(
        base, base + count * 8u, key);
    return hit == nullptr ? nullptr : hit[1];
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x0041ad40, nfs::shape4::LookupPair<NFS_COPY_LOCATION(bss_0092FEB0, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0x4)>);
NFS_DIAGNOSTIC_CODE(0x0041ad40, nfs::shape4::LookupPair<NFS_COPY_LOCATION(bss_0092FEB0, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0x4)>);
NFS_BIND_CODE(0x0041c340, nfs::shape4::AllocThreeFields);
NFS_DIAGNOSTIC_CODE(0x0041c340, nfs::shape4::AllocThreeFields);
NFS_BIND_CODE(0x0041c3c0, nfs::shape4::AllocThreeFields);
NFS_DIAGNOSTIC_CODE(0x0041c3c0, nfs::shape4::AllocThreeFields);
NFS_BIND_CODE(0x0041c4e0, nfs::shape4::AllocThreeFields);
NFS_DIAGNOSTIC_CODE(0x0041c4e0, nfs::shape4::AllocThreeFields);
NFS_BIND_CODE(0x0041c510, nfs::shape4::AllocThreeFields);
NFS_DIAGNOSTIC_CODE(0x0041c510, nfs::shape4::AllocThreeFields);

}  // namespace
