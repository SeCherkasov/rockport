#include "game/frontend/language/language_catalog.h"
#include "game/file/original_data/objects.h"
#include "game/file/language_block.h"

#include "core/original.h"
#include "game/file/bfile_system.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
void SetWord_7f0ef2(void* block, int selector, int value);

namespace {
LanguageBlockOwner* CurrentOwner() {
    typedef LanguageBlockOwner* OwnerPointer __attribute__((may_alias));
    return *reinterpret_cast<volatile OwnerPointer*>(NFS_AT(bss_0091CB20));
}

// Native 5182a5..5182cb retains the copied language word through both
// concatenations. The special branch retains three words, the other seven.
__attribute__((naked, noinline)) void AppendLanguagePath(char*, volatile int*) {
    asm volatile(
        "pushl %%esi\n\t"
        "movl 8(%%esp), %%esi\n\t"
        "movl 12(%%esp), %%eax\n\t"
        "movl (%%eax), %%eax\n\t"
        "cmpl $14, %%eax\n\tjl 1f\n\t"
        "cmpl $15, %%eax\n\tjg 1f\n\t"
        "pushl $" NFS_ASM_AT(rdata_0089B6B8, +0x0, 0x0089b6b8) "\n\t"  // 89b6b8
        "pushl %%esi\n\tpushl %%esi\n\t"
        "call %c0\n\taddl $12, %%esp\n\tjmp 2f\n\t"
        "1: pushl %%eax\n\tcall %c1\n\t"
        "pushl %%eax\n\tpushl %%esi\n\tpushl %%esi\n\tcall %c0\n\t"
        "pushl $" NFS_ASM_AT(rdata_0089B6B0, +0x0, 0x0089b6b0) "\n\t"  // 89b6b0
        "pushl %%esi\n\tpushl %%esi\n\tcall %c0\n\t"
        "addl $28, %%esp\n\t2: popl %%esi\n\tret"
        : : "i"(&::nfs::str::Concat),
            "i"(&::nfs::frontend::language::LanguageCatalog::NameForKey) : "memory");
}

// EDI holds the size and ESI the opened handle. The original call at 51832d
// returns its input untouched and its result is discarded. The five remaining
// calls leave eleven cdecl words to release together.
__attribute__((naked, noinline)) void ReadLanguageFile(const char*) {
    asm volatile(
        "pushl %%esi\n\tpushl %%edi\n\t"
        "movl 12(%%esp), %%edi\n\t"
        "pushl %%edi\n\tcall %c0\n\t"
        "pushl $1\n\tpushl $1\n\tpushl %%edi\n\t"
        "movl %%eax, %%edi\n\tcall %c1\n\t"
        "movl %%eax, %%esi\n\t"
        "movl " NFS_ASM_AT(bss_0091CB20, +0x0, 0x0091cb20) ", %%eax\n\t"
        "movl 16(%%eax), %%ecx\n\t"
        "pushl %%edi\n\tpushl %%ecx\n\tpushl %%esi\n\tcall %c2\n\t"
        "pushl %%esi\n\tcall %c3\n\t"
        "movl " NFS_ASM_AT(bss_0091CB20, +0x0, 0x0091cb20) ", %%ecx\n\t"
        "movl 16(%%ecx), %%edx\n\t"
        "pushl $0\n\tpushl $0\n\tpushl %%edx\n\tcall %c4\n\t"
        "addl $44, %%esp\n\tpopl %%edi\n\tpopl %%esi\n\tret"
        : : "i"(&GetSize), "i"(&BFileSystem::Open), "i"(&Read),
            "i"(&Close), "i"(&SetWord_7f0ef2) : "memory");
}

void EnsureBlockStorage() {
    // 5182cf captures this owner across HeapAlloc, even if the global changes.
    LanguageBlockOwner* const owner = CurrentOwner();
    if (static_cast<volatile LanguageBlockOwner*>(owner)->block == nullptr) {
        void* const allocation = memory::HeapAlloc(0x400u, 0u);
        static_cast<volatile LanguageBlockOwner*>(owner)->block = allocation;
    }
}
}  // namespace

void LanguageBlock::LoadBorrowed(volatile int* language) {
    if (CurrentOwner() == nullptr) return;
    char path[0x40];
    ::nfs::str::Copy(
        path, reinterpret_cast<const char*>(NFS_AT(rdata_0089B6C4)));
    AppendLanguagePath(path, language);
    EnsureBlockStorage();
    ReadLanguageFile(path);
    // Native owns no EH cleanup and does not size or validate the reused block.
}

// The input word is first read after the path-copy callback, at native51827e.
__attribute__((naked, noinline)) void LanguageBlock::Load(int) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        "call %c0\n\taddl $4, %%esp\n\tret"
        : : "i"(&LanguageBlock::LoadBorrowed) : "memory");
}

}  // namespace nfs::file
