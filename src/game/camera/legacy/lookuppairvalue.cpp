#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape10 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A field is looked for in a table of pairs, and the second word of the pair it
// was found in is the answer. The end of the table is worked out from a count
// kept beside its address, both in globals.
template <unsigned Field, auto Count, auto Base, unsigned Target>
unsigned NFS_THISCALL LookupPairValue(void* self) {
    void* key = At<void*>(self, Field);
    if (key == nullptr) {
        return 0u;
    }
    unsigned count = *reinterpret_cast<unsigned*>(Count.Address());
    unsigned char* base = *reinterpret_cast<unsigned char**>(Base.Address());
    void* found = CodeAt<void*(unsigned char*, unsigned char*, void*)>(
        Target)(base, base + count * 8u, key);
    if (found == nullptr) {
        return 0u;
    }
    return At<unsigned>(found, 4);
}

}  // namespace nfs::shape10

namespace {

NFS_BIND_CODE(0x0047a880, nfs::shape10::LookupPairValue<0x38u, NFS_COPY_LOCATION(bss_0092FEB0, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0x4), 0x5d51f0u>);
NFS_DIAGNOSTIC_CODE(0x0047a880, nfs::shape10::LookupPairValue<0x38u, NFS_COPY_LOCATION(bss_0092FEB0, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0x4), 0x5d51f0u>);

}  // namespace
