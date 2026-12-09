#include "core/original_data/shared/text_tokens.h"
#include "game/camera/controllers/camera_word_buffer.h"
#include "game/string/formatting/formatter.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "core/original_data/shared/objects.h"


namespace nfs::camera {
namespace {

// Print's three words remain pending through the quotient and allocation.
// The pair pointer is held, while divisor is the original fifth formal.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned FormatAndAllocate(CameraWordBuffer* owner, volatile unsigned* arguments) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned count;
    asm volatile(
        "movl 4(%%ebx),%%eax\n\tmovl 12(%%ebx),%%edi\n\t"
        "movl %%eax,0x10(%%esi)\n\tmovl (%%ebx),%%eax\n\tmovl (%%edi),%%ecx\n\t"
        "pushl %%eax\n\tmovl %%ecx,0x14(%%esi)\n\tmovl 4(%%edi),%%edx\n\t"
        "pushl %[format]\n\tpushl %%esi\n\tmovl %%edx,0x18(%%esi)\n\t"
        "call %c[print]\n\tflds 4(%%edi)\n\tfdivs 16(%%ebx)\n\t"
        "movl 0x10(%%esi),%%ecx\n\tshll $2,%%ecx\n\tpushl %%ecx\n\t"
        "fstps 0x20(%%esi)\n\tcall %c[allocate]\n\t"
        "movl 0x10(%%esi),%%ecx\n\tmovl %%eax,0x24(%%esi)\n\t"
        "addl $16,%%esp\n\tmovl %%ecx,%%eax"
        : "=a"(count)
        : "S"(owner), "b"(arguments), [format] "i"(NFS_AT(singleStringFormat)),
          [print] "i"(&::nfs::str::format::PrintfFormatter::PrintBuffer),
          [allocate] "i"(static_cast<void*(*)(unsigned)>(&memory::runtime::Allocate))
        : "ecx", "edx", "edi", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return count;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseWordsAndClear(CameraWordBuffer* owner, unsigned* words) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile("pushl %%ebx\n\tcall %c[release]\n\taddl $4,%%esp\n\t"
                 "movl $0,0x24(%%esi)"
        : : "S"(owner), "b"(words), [release] "i"(&memory::runtime::Release)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseBufferAndClearSlot(CameraWordBuffer* buffer, CameraWordBuffer* volatile* slot) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile("pushl %%ebx\n\tcall %c[release]\n\taddl $4,%%esp\n\t"
                 "movl $0,(%%esi)"
        : : "b"(buffer), "S"(slot), [release] "i"(&memory::runtime::Release)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

void CameraWordBuffer::Initialize(volatile unsigned* actualArguments) {
    unsigned heldCount = FormatAndAllocate(this, actualArguments);
    unsigned index = 0;
    while (index < heldCount) {
        // Both the data pointer and the count are reloaded on every turn.
        auto* const cell = reinterpret_cast<volatile unsigned*>(
            reinterpret_cast<unsigned>(words) + index * 4u);
        *cell = 0;
        heldCount = wordCount;
        ++index;
    }
    thirdWord = actualArguments[2];
}

void CameraWordBuffer::ReleaseWords() {
    unsigned* const held = words;
    if (held != nullptr) ReleaseWordsAndClear(this, held);
}

CameraWordBuffer* CameraWordBuffer::Delete(const volatile unsigned char& actualFlags) {
    ReleaseWords();
    // Native tests the original flags only after freeing the word storage.
    if ((actualFlags & 1u) != 0) memory::runtime::Release(this);
    return this;
}

void CameraWordBufferSet::ReleaseBuffers() {
    unsigned heldCount = count;
    unsigned index = 0;
    unsigned cursor = reinterpret_cast<unsigned>(this) + 0x34u;
    while (index < heldCount) {
        auto* const slot = reinterpret_cast<CameraWordBuffer* volatile*>(cursor);
        CameraWordBuffer* const held = *slot;
        if (held != nullptr) {
            held->ReleaseWords();
            ReleaseBufferAndClearSlot(held, slot);
        }
        heldCount = count;
        ++index;
        cursor += 4u;
    }
}

namespace {
void* ConstructArguments(CameraWordBuffer* owner, volatile unsigned* arguments) {
    owner->Initialize(arguments);
    return owner;
}
void* DeleteArguments(CameraWordBuffer* owner, const volatile unsigned char* flags) {
    return owner->Delete(flags[0]);
}
}  // namespace

__attribute__((naked, noipa))
void* NFS_THISCALL Construct_486190(void*, const char*, unsigned, unsigned,
                                  const unsigned*, float) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
                 : : [body] "i"(&ConstructArguments) : "memory");
}
__attribute__((naked, noipa))
void* NFS_THISCALL Delete_486380(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&DeleteArguments) : "memory");
}
void NFS_THISCALL FreeSlots_4864d0(void* owner) {
    static_cast<CameraWordBufferSet*>(owner)->ReleaseBuffers();
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00486190, nfs::camera::Construct_486190);
NFS_DIAGNOSTIC_CODE(0x00486190, nfs::camera::Construct_486190);
NFS_BIND_CODE(0x00486380, nfs::camera::Delete_486380);
NFS_DIAGNOSTIC_CODE(0x00486380, nfs::camera::Delete_486380);
NFS_BIND_CODE(0x004864d0, nfs::camera::FreeSlots_4864d0);
NFS_DIAGNOSTIC_CODE(0x004864d0, nfs::camera::FreeSlots_4864d0);
