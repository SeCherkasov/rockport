#include "game/frontend/garage/customization_channel_availability.h"
#include "core/hook.h"

namespace nfs::frontend::customization_channel_entries {

unsigned char __attribute__((used, noipa)) AttributeIncoming(
    CarCustomizeManager* owner, volatile unsigned* arguments) {
    return CustomizationChannelAvailability::CheckAttributeIncoming(owner, arguments);
}

unsigned char __attribute__((used, noipa)) KindIncoming(
    CarCustomizeManager* owner, volatile unsigned* arguments) {
    return CustomizationChannelAvailability::CheckKindIncoming(owner, arguments);
}

unsigned char __attribute__((naked, noipa)) NFS_THISCALL Attribute(
    CarCustomizeManager*, unsigned, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $8" : : "i"(&AttributeIncoming) : "memory");
}

unsigned char __attribute__((naked, noipa)) NFS_THISCALL Kind(
    CarCustomizeManager*, unsigned, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $8" : : "i"(&KindIncoming) : "memory");
}

}  // namespace nfs::frontend::customization_channel_entries

NFS_BIND_CODE(0x007b60e0, nfs::frontend::customization_channel_entries::Attribute);
NFS_DIAGNOSTIC_CODE(0x007b60e0, nfs::frontend::customization_channel_entries::Attribute);
NFS_BIND_CODE(0x007b6250, nfs::frontend::customization_channel_entries::Kind);
NFS_DIAGNOSTIC_CODE(0x007b6250, nfs::frontend::customization_channel_entries::Kind);
