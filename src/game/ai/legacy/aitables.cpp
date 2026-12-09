#include "game/sim/object_index_storage.h"
#include "game/sim/interface_index_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// Record, Value, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes_403010(void* base) {
    return static_cast<unsigned char*>(base);
}

}  // namespace

// 0x00403010, 44 bytes. Record `index` of the attribute array held at
// +0x08: the length is the halfword at +0x02 (0x00452940, thiscall), each
// record is 0x18 bytes from +0x08; an index at or past the length (`jae`)
// answers the default data area (0x006269B0, cdecl, pushed 0x18).
// Thiscall, `ret 0x4`.
using Length403010Fn = unsigned NFS_THISCALL(void* array);
using DefaultArea403010Fn = void*(unsigned size);

void* NFS_THISCALL Record_403010(void* self, unsigned index) {
    void* const array = At<void*>(self, 0x8);
    const unsigned length =
        ::nfs::CodeAt<Length403010Fn>(0x00452940u)(array);
    if (index < length) {
        return Bytes_403010(array) + index * 0x18u + 0x8u;
    }
    return ::nfs::Named<DefaultArea403010Fn>(&::nfs::attrib::DefaultValuePtr)(0x18u);
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0040B4D0, 16 bytes. Address of record `index` (0x30 bytes each) of the
// table at 0x0092D848. Cdecl, one word, bare `ret`.
void* Record_40b4d0(unsigned index) {
    return reinterpret_cast<void*>(::nfs::sim::RegisteredInterfaceIndices::Address() + index * 0x30u);
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0040DFB0, 17 bytes. The word at +0x0 of record `index` (0x60 bytes
// each) of the table whose first such word is at 0x0092CD24. Cdecl, one
// word, bare `ret`.
unsigned Value_40dfb0(unsigned index) {
    return Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)) + index * 0x60u);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00403010, nfs::ai::Record_403010);
NFS_DIAGNOSTIC_CODE(0x00403010, nfs::ai::Record_403010);
NFS_BIND_CODE(0x0040b4d0, nfs::ai::Record_40b4d0);
NFS_DIAGNOSTIC_CODE(0x0040b4d0, nfs::ai::Record_40b4d0);
NFS_BIND_CODE(0x0040dfb0, nfs::ai::Value_40dfb0);
NFS_DIAGNOSTIC_CODE(0x0040dfb0, nfs::ai::Value_40dfb0);
