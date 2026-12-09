#include "game/anim/legacy/class_008933cc.h"
#include "game/sim/registered_interface.h"
#include "game/sim/activity.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using Construct44f160AddFn = void NFS_THISCALL(void* map, unsigned key,
                                               void* handler);
using Construct44f160HookFn = unsigned(void* self, unsigned handler,
                                       unsigned zero, unsigned hash,
                                       unsigned last);

}  // namespace

// 0x0044F160: initialize the activity base, register its borrowed entry,
// publish the derived interface tables, and retain the final subscription.
// Thiscall with no stack arguments; returns the full original storage pointer.
void* NFS_THISCALL Class_008933CC::Initialize(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_008933CC*>(self);
    ::nfs::sim::SimActivity::Initialize(self, 1u);
    void* const map =
        self != nullptr ? static_cast<unsigned char*>(self) + 0x10 : nullptr;
    void* const entry = static_cast<unsigned char*>(self) + 0x48;
    At<unsigned>(entry, 0x0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    At<void*>(entry, 0x4) = map;
    ::nfs::CodeAt<Construct44f160AddFn>(0x005d7930u)(map,
                                                     sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::BustedActivityBinding>(),
                                                     entry);
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_00893384);
    obj->field_0 = NFS_AT(rdata_00893384, 0x48);
    obj->field_8 = NFS_AT(rdata_00893384, 0x40);
    obj->field_2c = NFS_AT(rdata_00893384, 0x2c);
    obj->field_38 = NFS_AT(rdata_00893384, 0x10);
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_00893384, 0x8);
    At<unsigned>(self, 0x50) = ::nfs::CodeAt<Construct44f160HookFn>(
        0x0044c380u)(self, reinterpret_cast<unsigned>(&Class_008933CC::BustedMessageEntry),
                    0u, 0xfea34c0au, 0u);
    return self;
}

// 0x00450570: allocate the original 0x54-byte instance and return its
// activity interface at +0x2C. Both original null-result branches remain.
void* Class_008933CC::Create() {
    void* const block = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x54u, nullptr);
    if (block == nullptr) {
        return nullptr;
    }
    unsigned char* const object = static_cast<unsigned char*>(
        Class_008933CC::Initialize(block));
    if (object == nullptr) {
        return nullptr;
    }
    return object + 0x2c;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044f160, nfs::anim::Class_008933CC::Initialize);
NFS_DIAGNOSTIC_CODE(0x0044f160, nfs::anim::Class_008933CC::Initialize);
NFS_BIND_CODE(0x00450570, nfs::anim::Class_008933CC::Create);
NFS_DIAGNOSTIC_CODE(0x00450570, nfs::anim::Class_008933CC::Create);
