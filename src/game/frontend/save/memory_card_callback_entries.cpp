#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardCallbackEntries {
    static void NFS_THISCALL Idle(void*) {
        MemoryCard::ReportIdleState();
    }
    static void NFS_THISCALL Pair(void*, unsigned, unsigned) {
        MemoryCard::ReportPairReceived();
    }
    static int NFS_THISCALL Acknowledge(void*, unsigned) {
        return MemoryCard::AcknowledgeRecord();
    }
    static void NFS_THISCALL Notify(void*) {
        MemoryCard::ReportStatusNotification();
    }
    static unsigned DecodeIncoming(const volatile unsigned* value) {
        return MemoryCard::DecodeRequestValueBorrowed(*value);
    }
    static int ResolveIncoming(volatile MemoryCardBufferQuery* incoming) {
        return MemoryCard::ResolveSaveBufferBorrowed(*incoming);
    }
    static void OpenIncoming(void* const volatile* words) {
        MemoryCard::OpenSaveSelectionBorrowed(words[0], words[1]);
    }
    // Each raw callback ignores ECX. Borrow its real incoming words so the
    // replay and package callbacks can publish into those same cells.
    __attribute__((naked, noipa)) static unsigned NFS_THISCALL Decode(void*, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                     :: "i"(&DecodeIncoming) : "memory");
    }
    __attribute__((naked, noipa)) static int NFS_THISCALL Resolve(
        void*, void*, void*, void*, void**, void**) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $20"
                     :: "i"(&ResolveIncoming) : "memory");
    }
    __attribute__((naked, noipa)) static void NFS_STDCALL Open(void*, void*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
                     :: "i"(&OpenIncoming) : "memory");
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00518fe0, nfs::frontend::MemoryCardCallbackEntries::Idle);
NFS_DIAGNOSTIC_CODE(0x00518fe0, nfs::frontend::MemoryCardCallbackEntries::Idle);
NFS_BIND_CODE(0x00519010, nfs::frontend::MemoryCardCallbackEntries::Pair);
NFS_DIAGNOSTIC_CODE(0x00519010, nfs::frontend::MemoryCardCallbackEntries::Pair);
NFS_BIND_CODE(0x00519030, nfs::frontend::MemoryCardCallbackEntries::Acknowledge);
NFS_DIAGNOSTIC_CODE(0x00519030, nfs::frontend::MemoryCardCallbackEntries::Acknowledge);
NFS_BIND_CODE(0x00519100, nfs::frontend::MemoryCardCallbackEntries::Notify);
NFS_DIAGNOSTIC_CODE(0x00519100, nfs::frontend::MemoryCardCallbackEntries::Notify);
NFS_BIND_CODE(0x00519120, nfs::frontend::MemoryCardCallbackEntries::Decode);
NFS_DIAGNOSTIC_CODE(0x00519120, nfs::frontend::MemoryCardCallbackEntries::Decode);
NFS_BIND_CODE(0x005192f0, nfs::frontend::MemoryCardCallbackEntries::Resolve);
NFS_DIAGNOSTIC_CODE(0x005192f0, nfs::frontend::MemoryCardCallbackEntries::Resolve);
NFS_BIND_CODE(0x005191e0, nfs::frontend::MemoryCardCallbackEntries::Open);
NFS_DIAGNOSTIC_CODE(0x005191e0, nfs::frontend::MemoryCardCallbackEntries::Open);
