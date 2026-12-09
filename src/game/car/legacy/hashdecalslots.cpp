#include "game/car/original_data/decal_slot_hash.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



namespace nfs::car {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A string constant of the image, read and never written, at exactly the
// address the original names.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x0088B4F0. Twenty-six decal slot names, in the order the body writes them.
void HashDecalSlots_88b4f0() {
    using HashFn = unsigned(const char*);
    HashFn* const hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);

    NFS_OBJ(bss_009B3670) = hash(Text(NFS_AT(rdata_008B569C)));
    NFS_OBJ(decalSlotHash) = hash(Text(NFS_AT(rdata_008B5688)));
    NFS_OBJ(bss_009B3678) = hash(Text(NFS_AT(rdata_008B567C)));
    NFS_OBJ(bss_009B367C) = hash(Text(NFS_AT(rdata_008B566C)));
    NFS_OBJ(bss_009B3680) = hash(Text(NFS_AT(rdata_008B5660)));
    NFS_OBJ(bss_009B3684) = hash(Text(NFS_AT(rdata_008B5648)));
    NFS_OBJ(bss_009B3688) = hash(Text(NFS_AT(rdata_008B5638)));
    NFS_OBJ(bss_009B368C) = hash(Text(NFS_AT(rdata_008B5624)));
    NFS_OBJ(bss_009B3690) = hash(Text(NFS_AT(rdata_008B5610)));
    NFS_OBJ(bss_009B3694) = hash(Text(NFS_AT(rdata_008B55F8)));
    NFS_OBJ(bss_009B3698) = hash(Text(NFS_AT(rdata_008B55E4)));
    NFS_OBJ(bss_009B369C) = hash(Text(NFS_AT(rdata_008B55D0)));
    NFS_OBJ(bss_009B36A0) = hash(Text(NFS_AT(rdata_008B55C4)));
    NFS_OBJ(bss_009B36A4) = hash(Text(NFS_AT(rdata_008B55AC)));
    NFS_OBJ(bss_009B36A8) = hash(Text(NFS_AT(rdata_008B5598)));
    NFS_OBJ(bss_009B36AC) = hash(Text(NFS_AT(rdata_008B5584)));
    NFS_OBJ(bss_009B36B0) = hash(Text(NFS_AT(rdata_008B5570)));
    NFS_OBJ(bss_009B36B4) = hash(Text(NFS_AT(rdata_008B5558)));
    NFS_OBJ(bss_009B36B8) = hash(Text(NFS_AT(rdata_008B5544)));
    NFS_OBJ(bss_009B36BC) = hash(Text(NFS_AT(rdata_008B5538)));
    NFS_OBJ(bss_009B36C0) = hash(Text(NFS_AT(rdata_008B5524)));
    NFS_OBJ(bss_009B36C4) = hash(Text(NFS_AT(rdata_008B5510)));
    NFS_OBJ(bss_009B36C8) = hash(Text(NFS_AT(rdata_008B54F8)));
    NFS_OBJ(bss_009B36CC) = hash(Text(NFS_AT(rdata_008B54E0)));
    NFS_OBJ(bss_009B36D0) = hash(Text(NFS_AT(rdata_008B54C4)));
    Global<unsigned>(NFS_AT(bss_009B36D4)) = hash(Text(NFS_AT(rdata_008B54AC)));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0088b4f0, nfs::car::HashDecalSlots_88b4f0);
NFS_DIAGNOSTIC_CODE(0x0088b4f0, nfs::car::HashDecalSlots_88b4f0);
