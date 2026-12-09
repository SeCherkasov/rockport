#include "game/file/async/queuedfilebundle.h"
#include "game/file/original_data/objects.h"
#include "game/file/async/queued_file_service.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include <new>

namespace nfs::file {
QueuedFileBundle* QueuedFileBundle::Construct(void* storage) {
    auto* const self = ::new (storage) QueuedFileBundle;
    // Native64CD90 clears only this prefix, count before pool.
    volatile QueuedFileBundle* const target = self;
    target->buffer = nullptr;
    target->start = 0;
    target->end = 0;
    target->totalBytes = 0;
    target->count = 0;
    target->pool = 0;
    return self;
}
void QueuedFileBundle::Destroy() {
    void* const held = *reinterpret_cast<void* volatile*>(&buffer);
    if (held != nullptr) memory::HeapFree(held);
    // The native destructor leaves the released pointer in place.
}
QueuedFileBundle* QueuedFileBundle::Delete(unsigned flags) {
    const volatile unsigned incoming = flags;
    return DeleteIncoming(incoming);
}
QueuedFileBundle* QueuedFileBundle::DeleteIncoming(const volatile unsigned& flags) {
    Destroy();
    // Native64CE12 samples original S4 only AFTER HeapFree returns.
    const auto* const low = reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((*low & 1u) != 0u) {
        QueuedFileService::RequestPool()->ReleaseObject(this);
    }
    return this;
}
void QueuedFileService::ShutdownRequestPool() {
    auto* const pool = *reinterpret_cast<memory::SlotPool* volatile*>(NFS_AT_INT(bss_00925900));
    if (pool != nullptr) memory::SlotPoolManager::Current().Destroy(pool);
    // Native64CE80 does not clear the slot or wait for queued records.
}
namespace {
void NFS_THISCALL DestroyBundle(QueuedFileBundle* self) { self->Destroy(); }
__attribute__((noipa, force_align_arg_pointer))
QueuedFileBundle* DeleteBundle(QueuedFileBundle* self, const volatile unsigned* flags) {
    return self->DeleteIncoming(*flags);
}
}
NFS_TAKES_ECX_CDECL __attribute__((naked)) QueuedFileBundle* ConstructBundle_64cd90() {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0, %%eax\n\tcall *%%eax\n\t"
        "lea 4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "xor %%ecx, %%ecx\n\tret"
        :: "i"(&QueuedFileBundle::Construct));
    __builtin_unreachable();
}
NFS_TAKES_ECX_CDECL __attribute__((naked)) QueuedFileBundle* DeleteBundle_64ce00(void*, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0, %%eax\n\tcall *%%eax\n\t"
        "lea 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: "i"(&DeleteBundle));
    __builtin_unreachable();
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0064cd90, nfs::file::ConstructBundle_64cd90);
NFS_DIAGNOSTIC_CODE(0x0064cd90, nfs::file::ConstructBundle_64cd90);
NFS_BIND_CODE(0x0064cdb0, nfs::file::DestroyBundle);
NFS_DIAGNOSTIC_CODE(0x0064cdb0, nfs::file::DestroyBundle);
NFS_BIND_CODE(0x0064ce00, nfs::file::DeleteBundle_64ce00);
NFS_DIAGNOSTIC_CODE(0x0064ce00, nfs::file::DeleteBundle_64ce00);
NFS_BIND_CODE(0x0064ce80, nfs::file::QueuedFileService::ShutdownRequestPool);
NFS_DIAGNOSTIC_CODE(0x0064ce80, nfs::file::QueuedFileService::ShutdownRequestPool);
