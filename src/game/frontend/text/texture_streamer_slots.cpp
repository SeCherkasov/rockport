#include "game/frontend/text/sillytexturestreamermanager.h"

#include "core/hook.h"
#include "game/file/archives/stream_pack_entry_residency.h"

namespace nfs::frontend {

void SillyTextureStreamerManager::ClearSlot(volatile TextureStreamSlot& slot) {
    slot.value = nullptr;
    slot.completed = 0;
}

void SillyTextureStreamerManager::ReleaseValueFromCell(
    SillyTextureStreamerManager* self, volatile unsigned& valueCell) {
    // Native 56A8E0 keeps the requested value in EBP while reusing original S+4
    // as the release callback's scratch word for every matching slot.
    const unsigned wanted = valueCell;
    auto* const fields = static_cast<volatile SillyTextureStreamerManager*>(self);
    for (unsigned index = 0; index != 4; ++index) {
        volatile TextureStreamSlot& slot = fields->slots[index];
        void* const held = slot.value;
        if (reinterpret_cast<unsigned>(held) == wanted) {
            valueCell = reinterpret_cast<unsigned>(held);
            file::StreamPackEntryResidency::ReleaseTextureReferences(
                const_cast<const unsigned*>(&valueCell), 1);
            ClearSlot(slot);
        }
    }
}

void SillyTextureStreamerManager::ReleaseCompletedValues(
    SillyTextureStreamerManager* self) {
    auto* const fields = static_cast<volatile SillyTextureStreamerManager*>(self);
    for (unsigned index = 0; index != 4; ++index) {
        volatile TextureStreamSlot& slot = fields->slots[index];
        if (slot.completed != 0) {
            const unsigned held = reinterpret_cast<unsigned>(slot.value);
            file::StreamPackEntryResidency::ReleaseTextureReferences(&held, 1);
            ClearSlot(slot);
        }
    }
}

unsigned SillyTextureStreamerManager::ReadValueStatus(
    SillyTextureStreamerManager* self, void* value) {
    auto* const fields = static_cast<volatile SillyTextureStreamerManager*>(self);
    for (unsigned index = 0; index != 4; ++index) {
        volatile TextureStreamSlot& slot = fields->slots[index];
        if (slot.value == value) {
            return slot.completed;
        }
    }
    return 0;
}

__attribute__((naked)) void NFS_THISCALL SillyTextureStreamerManager::ReleaseValue(
    SillyTextureStreamerManager*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t"
        : : [body] "i"(&SillyTextureStreamerManager::ReleaseValueFromCell) : "memory");
}

__attribute__((naked)) void NFS_THISCALL SillyTextureStreamerManager::ReleaseCompleted(
    SillyTextureStreamerManager*) {
    // Native 56A930 restores its incoming ECX after the four-slot walk.
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset ecx, 0\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore ecx\n\tret\n\t"
        : : [body] "i"(&SillyTextureStreamerManager::ReleaseCompletedValues) : "memory");
}

__attribute__((naked)) unsigned NFS_THISCALL SillyTextureStreamerManager::StatusForValue(
    SillyTextureStreamerManager*, void*) {
    // Both native paths zero the upper EAX bytes; ECX remains the manager.
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset ecx, 0\n\t"
        "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore ecx\n\tret $4\n\t"
        : : [body] "i"(&SillyTextureStreamerManager::ReadValueStatus) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056a8e0, nfs::frontend::SillyTextureStreamerManager::ReleaseValue);
NFS_DIAGNOSTIC_CODE(0x0056a8e0, nfs::frontend::SillyTextureStreamerManager::ReleaseValue);
NFS_BIND_CODE(0x0056a930, nfs::frontend::SillyTextureStreamerManager::ReleaseCompleted);
NFS_DIAGNOSTIC_CODE(0x0056a930, nfs::frontend::SillyTextureStreamerManager::ReleaseCompleted);
NFS_BIND_CODE(0x0056a970, nfs::frontend::SillyTextureStreamerManager::StatusForValue);
NFS_DIAGNOSTIC_CODE(0x0056a970, nfs::frontend::SillyTextureStreamerManager::StatusForValue);
