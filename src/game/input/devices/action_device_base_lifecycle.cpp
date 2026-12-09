#include "core/hook.h"
#include "game/input/devices/action_device_table.h"
#include "game/input/devices/action_device_base.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/sim/interface_registry.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

sim::InterfaceRegistry* RegistrationList(ActionDeviceBase* device) {
    return reinterpret_cast<sim::InterfaceRegistry*>(
        reinterpret_cast<unsigned>(device) + offsetof(ActionDeviceBase, registrationStorage));
}

}  // namespace

__attribute__((naked, noipa)) unsigned char NFS_THISCALL BaseActionDeviceDefaultSlot1(const ActionDeviceBase*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL BaseActionDeviceDefaultSlot2(const ActionDeviceBase*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

// Unlike slots 1 and 2, the two entries clear all of EAX.
template <unsigned Slot>
__attribute__((naked, noipa)) unsigned NFS_THISCALL BaseActionDeviceDefaultWord(const ActionDeviceBase*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

void ActionDeviceBase::Initialize(unsigned channelIndex) {
    sim::InterfaceRegistry::Initialize(RegistrationList(this), 4u);
    auto* const fields = static_cast<volatile ActionDeviceBase*>(this);
    fields->channel = channelIndex;
    fields->vtable = NFS_AT(rdata_008A7B50);
    fields->field_28 = 0x3f800000u;
}

void ActionDeviceBase::Destroy() {
    static_cast<volatile ActionDeviceBase*>(this)->vtable =
        NFS_AT(rdata_008A7B50);
    stl::ReleaseFastEightByteVectorStorage(RegistrationList(this));
}

void* ActionDeviceBase::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u &&
        Opaque(reinterpret_cast<unsigned>(this)) != 0u) {
        memory::FastMem::Global().Free(this, 0x2cu, nullptr);
    }
    return this;
}

namespace {

__attribute__((force_align_arg_pointer, noipa))
void* DeleteBaseActionDeviceStorage(ActionDeviceBase* object, unsigned* argument) {
    return object->Delete(*argument);
}

}  // namespace

void* NFS_THISCALL ActionDeviceBase::DeleteEntry(ActionDeviceBase*, unsigned) {
    // Keep the caller's stack word live across the callbacks in the owner.
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteBaseActionDeviceStorage) : "memory");
}

}  // namespace nfs::input

NFS_BIND_CODE(0x00633e20, nfs::input::BaseActionDeviceDefaultSlot1);
NFS_DIAGNOSTIC_CODE(0x00633e20, nfs::input::BaseActionDeviceDefaultSlot1);

NFS_BIND_CODE(0x00633e30, nfs::input::BaseActionDeviceDefaultSlot2);
NFS_DIAGNOSTIC_CODE(0x00633e30, nfs::input::BaseActionDeviceDefaultSlot2);

NFS_BIND_CODE(0x00633e40, nfs::input::BaseActionDeviceDefaultWord<8>);
NFS_DIAGNOSTIC_CODE(0x00633e40, nfs::input::BaseActionDeviceDefaultWord<8>);

NFS_BIND_CODE(0x00633e50, nfs::input::BaseActionDeviceDefaultWord<9>);
NFS_DIAGNOSTIC_CODE(0x00633e50, nfs::input::BaseActionDeviceDefaultWord<9>);
