#include "game/anim/legacy/class_008933cc.h"
#include "game/sim/activity.h"
#include "game/memory/legacy/memory.h"
#include "game/message/events/hermes_handler.h"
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

using Destroy4457d0UnlinkFn = void NFS_THISCALL(void* list, void* item);

}  // namespace

// 0x004457D0: restore the derived tables, release the held subscription,
// unlink the borrowed +0x48 entry, then destroy the activity base.
// The subscription field is not cleared. Thiscall0, accepted void/plain RET;
// the existing unwind-only boundary adds no resource cleanup or EAX promise.
void NFS_THISCALL Class_008933CC::Destroy(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_008933CC*>(self);
    unsigned char* const part = static_cast<unsigned char*>(self) + 0x48;
    obj->field_0 = NFS_AT(rdata_00893384, 0x48);
    obj->field_8 = NFS_AT(rdata_00893384, 0x40);
    obj->field_2c = NFS_AT(rdata_00893384, 0x2c);
    obj->field_38 = NFS_AT(rdata_00893384, 0x10);
    At<unsigned>(part, 0x0) = NFS_AT(rdata_00893384, 0x8);
    void* const handler = At<void*>(self, 0x50);
    if (handler != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(handler));
    }
    At<unsigned>(part, 0x0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Destroy4457d0UnlinkFn>(0x005d5a50u)(At<void*>(part, 0x4),
                                                      part);
    reinterpret_cast<::nfs::sim::SimActivity*>(self)->Destroy();
}

// 0x004493A0: destroy first, then optionally return the original 0x54-byte
// allocation to FastMem. The full original storage pointer is always returned.
void* NFS_THISCALL Class_008933CC::Delete(void* self, unsigned flags) {
    Class_008933CC::Destroy(self);
    if ((flags & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x54, nullptr);
    }
    return self;
}


template <unsigned Offset, auto Delete>
void* NFS_THISCALL DeleteFromInterface(void* face, unsigned flags) {
    return Delete(static_cast<char*>(face) - Offset, flags);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004457d0, nfs::anim::Class_008933CC::Destroy);
NFS_DIAGNOSTIC_CODE(0x004457d0, nfs::anim::Class_008933CC::Destroy);
NFS_BIND_CODE(0x004493a0, nfs::anim::Class_008933CC::Delete);
NFS_DIAGNOSTIC_CODE(0x004493a0, nfs::anim::Class_008933CC::Delete);

NFS_BIND_CODE(0x00448c60, nfs::anim::DeleteFromInterface<0x08u, &nfs::anim::Class_008933CC::Delete>);
NFS_DIAGNOSTIC_CODE(0x00448c60, nfs::anim::DeleteFromInterface<0x08u, &nfs::anim::Class_008933CC::Delete>);
NFS_BIND_CODE(0x00448c70, nfs::anim::DeleteFromInterface<0x2cu, &nfs::anim::Class_008933CC::Delete>);
NFS_DIAGNOSTIC_CODE(0x00448c70, nfs::anim::DeleteFromInterface<0x2cu, &nfs::anim::Class_008933CC::Delete>);
NFS_BIND_CODE(0x00448c80, nfs::anim::DeleteFromInterface<0x38u, &nfs::anim::Class_008933CC::Delete>);
NFS_DIAGNOSTIC_CODE(0x00448c80, nfs::anim::DeleteFromInterface<0x38u, &nfs::anim::Class_008933CC::Delete>);
NFS_BIND_CODE(0x00448c90, nfs::anim::DeleteFromInterface<0x48u, &nfs::anim::Class_008933CC::Delete>);
NFS_DIAGNOSTIC_CODE(0x00448c90, nfs::anim::DeleteFromInterface<0x48u, &nfs::anim::Class_008933CC::Delete>);
