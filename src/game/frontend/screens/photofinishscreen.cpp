#include "game/frontend/screens/photofinishscreen.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"

namespace nfs::frontend {
PhotoFinishScreen* PhotoFinishScreen::ConstructFromCell(
    PhotoFinishScreen* self, volatile unsigned& incoming) {
    // Native58E64A captures setup before base construction. Later the original
    // public S4 is the event allocation cell at58E71E, not a private copy.
    void* const setup = reinterpret_cast<void*>(incoming);
    return self->Initialize(setup, incoming);
}

// Native58E630..58E797,360bytes; thiscall1/RET4, full self pointer reply.
// Existing Initialize owns the accepted base/streamer/event cleanup credits.
PhotoFinishScreen* NFS_THISCALL PhotoFinishScreen::Construct(PhotoFinishScreen*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&ConstructFromCell) : "memory");
}

// Canonical thiscall0 entry for accepted native destructor57D880.
void NFS_THISCALL PhotoFinishScreen::DestroyEntry(PhotoFinishScreen* self) {
    self->Destroy();
}

PhotoFinishScreen* PhotoFinishScreen::DeleteFromFlags(
    PhotoFinishScreen* self, const volatile unsigned char& flags) {
    DestroyEntry(self);
    // Native58E7A8 reads only the low byte of original S4 after destruction.
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

// Native58E7A0..58E7BD,30bytes; held self survives the conditional CRT release.
PhotoFinishScreen* NFS_THISCALL PhotoFinishScreen::Delete(PhotoFinishScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058e630, nfs::frontend::PhotoFinishScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x0058e630, nfs::frontend::PhotoFinishScreen::Construct);
NFS_BIND_CODE(0x0058e7a0, nfs::frontend::PhotoFinishScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0058e7a0, nfs::frontend::PhotoFinishScreen::Delete);

NFS_BIND_CODE(0x0057d880, nfs::frontend::PhotoFinishScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0057d880, nfs::frontend::PhotoFinishScreen::DestroyEntry);
