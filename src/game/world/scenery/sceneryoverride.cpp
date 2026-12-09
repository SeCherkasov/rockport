#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void* RecordAt_723c90(unsigned index);
}  // namespace nfs::car
namespace nfs::world {
unsigned NFS_THISCALL Notify_728920(void* self);
}  // namespace nfs::world



// Scenery override records (six bytes, behind 0x009A3A64): bit 4 of the
// flag byte at +0x04 set or cleared, then the record's overrides are
// re-applied through Notify_728920 (world/scenery.cpp, thiscall on the
// record, answer in eax).

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

using Notify667c10Fn = unsigned NFS_THISCALL(void* record);
using Record66b7b0Fn = void*(unsigned index);

// 0x00667C10, 9 bytes. Bit 4 of +0x04 cleared,
// then 0x00728920 on the record (tail jump). Thiscall, bare `ret`.
unsigned NFS_THISCALL ClearFlag_667c10(void* self) {
    At<unsigned char>(self, 0x4) &= 0xefu;
    return ::nfs::Named<Notify667c10Fn>(&::nfs::world::Notify_728920)(self);
}

// 0x00667C20, 9 bytes. Bit 4 of +0x04 set,
// then 0x00728920 on the record (tail jump). Thiscall, bare `ret`.
unsigned NFS_THISCALL SetFlag_667c20(void* self) {
    At<unsigned char>(self, 0x4) |= 0x10u;
    return ::nfs::Named<Notify667c10Fn>(&::nfs::world::Notify_728920)(self);
}

// 0x0066B7B0, 28 bytes. The record numbered by
// the word at +0x2C (0x00723C90, cdecl); when there is one, as
// 0x00667C10 on it; else 0 (the null record in eax). Thiscall, bare `ret`.
unsigned NFS_THISCALL ClearRecordFlag_66b7b0(void* self) {
    void* const record =
        ::nfs::Named<Record66b7b0Fn>(&::nfs::car::RecordAt_723c90)(At<unsigned>(self, 0x2c));
    if (record == nullptr) {
        return 0u;
    }
    At<unsigned char>(record, 0x4) &= 0xefu;
    return ::nfs::Named<Notify667c10Fn>(&::nfs::world::Notify_728920)(record);
}

// 0x0066B7F0, 28 bytes. As 0x0066B7B0 with the
// bit set. Thiscall, bare `ret`.
unsigned NFS_THISCALL SetRecordFlag_66b7f0(void* self) {
    void* const record =
        ::nfs::Named<Record66b7b0Fn>(&::nfs::car::RecordAt_723c90)(At<unsigned>(self, 0x2c));
    if (record == nullptr) {
        return 0u;
    }
    At<unsigned char>(record, 0x4) |= 0x10u;
    return ::nfs::Named<Notify667c10Fn>(&::nfs::world::Notify_728920)(record);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00667c10, nfs::world::ClearFlag_667c10);
NFS_DIAGNOSTIC_CODE(0x00667c10, nfs::world::ClearFlag_667c10);
NFS_BIND_CODE(0x00667c20, nfs::world::SetFlag_667c20);
NFS_DIAGNOSTIC_CODE(0x00667c20, nfs::world::SetFlag_667c20);
NFS_BIND_CODE(0x0066b7b0, nfs::world::ClearRecordFlag_66b7b0);
NFS_DIAGNOSTIC_CODE(0x0066b7b0, nfs::world::ClearRecordFlag_66b7b0);
NFS_BIND_CODE(0x0066b7f0, nfs::world::SetRecordFlag_66b7f0);
NFS_DIAGNOSTIC_CODE(0x0066b7f0, nfs::world::SetRecordFlag_66b7f0);
