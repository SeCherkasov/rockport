#include "core/field.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/xlen.h"

namespace nfs::stl {

void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);

}  // namespace nfs::stl

namespace nfs::sweep25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00413CE0 and 0x00413DD0: three-way dispatch on the type token the argument
// carries. Each arm looks the token's own object up in the sorted eight-byte
// list the subject keeps at [+0x30][+0x04] and remembers the answer in one of
// three fields. A token that matches none of the three leaves all three alone.
template <auto Type0, unsigned Key0, unsigned Field0, auto Type1,
          unsigned Key1, unsigned Field1, auto Type2, unsigned Key2,
          unsigned Field2>
void NFS_THISCALL BindThreeTypes(void* self, void* const* token) {
    void* const kind = *token;
    void* const list = At<void*>(At<void*>(self, 0x30), 0x4);
    if (kind == Global<void*>(Type0.Address())) {
        At<void*>(self, Field0) = ::nfs::stl::SortedFindValue8(list,
            CodeAddress(Key0));
        return;
    }
    if (kind == Global<void*>(Type1.Address())) {
        At<void*>(self, Field1) = ::nfs::stl::SortedFindValue8(list,
            CodeAddress(Key1));
        return;
    }
    if (kind == Global<void*>(Type2.Address())) {
        At<void*>(self, Field2) = ::nfs::stl::SortedFindValue8(list,
            CodeAddress(Key2));
    }
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x00413dd0,
            nfs::sweep25::BindThreeTypes<NFS_COPY_LOCATION(bss_009261B8), 0x00403f90u, 0x50u,
                                         NFS_COPY_LOCATION(bss_0092C5E0), 0x004039f0u, 0x48u,
                                         NFS_COPY_LOCATION(bss_0092C5A0), 0x00404020u, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00413dd0,
            nfs::sweep25::BindThreeTypes<NFS_COPY_LOCATION(bss_009261B8), 0x00403f90u, 0x50u,
                                         NFS_COPY_LOCATION(bss_0092C5E0), 0x004039f0u, 0x48u,
                                         NFS_COPY_LOCATION(bss_0092C5A0), 0x00404020u, 0x4cu>);
