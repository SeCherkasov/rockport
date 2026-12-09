#include "game/memory/pools/fast_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/containers/pair_range.h"
#include "game/containers/word_record_range.h"
#include "game/containers/word_range.h"
#include "game/stl/legacy/xlen.h"
#include "game/runtime/exceptions/cxx_exception_record.h"
#include "platform/native_frame_unwind.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/message/observers/observer_list.h"

// These reserve entries keep their own native exception registrations and
// state-0 fresh-buffer cleanup. The saved count word is read from the caller
// frame, and each copy receives the original five raw stack words.
// Reserve_5d7360 also retains the existing null-first room guard after Destroy.
// Allocation/copy/free implementations and unknown callers have separate
// contracts; this file does not infer their exception or register behavior.

namespace nfs::stl {
namespace {

struct WideVector {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04
    unsigned char* last;    // +0x08
    unsigned char* end;     // +0x0c
};

// The outer uninitialized_copy, in the three arguments the callee reads.
using CopyFn = unsigned char*(unsigned char* first, unsigned char* last,
                              unsigned char* dest);

// The member that gives an array back: the pointer and the count.
using FreeArrayFn = void NFS_THISCALL(void* self, unsigned char* block,
                                      unsigned count);

// _Destroy over the old range, where the element is not plain. The original
// hands it the range, the vector and the count.
using DestroyFn = void(unsigned char* first, unsigned char* last, void* self,
                       unsigned count);

// size() and capacity(), with the STL's own null guard: an empty vector
// answers zero without subtracting anything.
template <unsigned Width>
unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr
               ? static_cast<unsigned>((end - base) / static_cast<int>(Width))
               : 0u;
}

// FreeAt of nought means the block goes straight back to the pool, and
// DestroyAt of nought that the element has nothing to let go of.
template <unsigned Width, unsigned CopyAt, unsigned FreeAt, bool Tagged,
          unsigned DestroyAt = 0u>
void NFS_THISCALL ReserveAt(void* vector, unsigned count) {
    WideVector* const self = static_cast<WideVector*>(vector);
    const char* const tag = Tagged ? memory::kStlTag : nullptr;

    if (count > 0xffffffffu / Width) {
        ::nfs::stl::ThrowVectorTooLong();
    }
    if (Count<Width>(self->first, self->end) >= count) {
        return;
    }

    unsigned char* const buffer =
        count != 0u ? static_cast<unsigned char*>(
                          memory::PoolAlloc(count * Width, tag))
                    : nullptr;
    ::nfs::CodeAt<CopyFn>(CopyAt)(self->first, self->last, buffer);

    const unsigned size = Count<Width>(self->first, self->last);
    if (self->first != nullptr) {
        if (DestroyAt != 0u) {
            ::nfs::CodeAt<DestroyFn>(DestroyAt)(self->first, self->last, self,
                                                count);
        }
        const unsigned room = Count<Width>(self->first, self->end);
        if (FreeAt != 0u) {
            ::nfs::CodeAt<FreeArrayFn>(FreeAt)(self, self->first, room);
        } else {
            memory::PoolFree(self->first, room * Width, tag);
        }
    }
    self->end = buffer + count * Width;
    self->last = buffer + size * Width;
    self->first = buffer;
}

}  // namespace

// The vector is taken as a void pointer and cast inside: naming the local
// structure in the signature would put the anonymous namespace into the
// mangled name, and make abi looks the symbol up by name.

void NFS_THISCALL Reserve_438810([[maybe_unused]] void* vector,
                                [[maybe_unused]] unsigned count) {
    // Keep the native state-0 fresh-buffer catch, saved formals and publications.
    // Lower allocation/copy/free providers retain their existing defenses.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x00438810: push ebp
        ".byte 0x55\n\t"
        // 0x00438811: mov ebp, esp
        ".byte 0x8b,0xec\n\t"
        // 0x00438813: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x00438815: push 0x868d00
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8817920) "\n\t"
        // 0x0043881A: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x00438820: push eax
        ".byte 0x50\n\t"
        // 0x00438821: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x00438828: sub esp, 0x10
        ".byte 0x83,0xec,0x10\n\t"
        // 0x0043882B: mov eax, dword ptr [ebp + 8]
        ".byte 0x8b,0x45,0x08\n\t"
        // 0x0043882E: cmp eax, 0x7ffffff
        ".byte 0x3d,0xff,0xff,0xff,0x07\n\t"
        // 0x00438833: push ebx
        ".byte 0x53\n\t"
        // 0x00438834: push esi
        ".byte 0x56\n\t"
        // 0x00438835: push edi
        ".byte 0x57\n\t"
        // 0x00438836: mov esi, ecx
        ".byte 0x8b,0xf1\n\t"
        // 0x00438838: mov dword ptr [ebp - 0x10], esp
        ".byte 0x89,0x65,0xf0\n\t"
        // 0x0043883B: mov dword ptr [ebp - 0x1c], esi
        ".byte 0x89,0x75,0xe4\n\t"
        // 0x0043883E: jbe 0x438845
        ".byte 0x76\n\t"
        ".byte .Lreserve_438810_438845 - . - 1\n\t"
        // 0x00438840: call 0x435a60
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4414048) " - . - 4\n\t"
        ".Lreserve_438810_438845: \n\t"
        // 0x00438845: mov edx, dword ptr [esi + 4]
        ".byte 0x8b,0x56,0x04\n\t"
        // 0x00438848: xor edi, edi
        ".byte 0x33,0xff\n\t"
        // 0x0043884A: cmp edx, edi
        ".byte 0x3b,0xd7\n\t"
        // 0x0043884C: jne 0x438852
        ".byte 0x75\n\t"
        ".byte .Lreserve_438810_438852 - . - 1\n\t"
        // 0x0043884E: xor ecx, ecx
        ".byte 0x33,0xc9\n\t"
        // 0x00438850: jmp 0x43885a
        ".byte 0xeb\n\t"
        ".byte .Lreserve_438810_43885a - . - 1\n\t"
        ".Lreserve_438810_438852: \n\t"
        // 0x00438852: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x00438855: sub ecx, edx
        ".byte 0x2b,0xca\n\t"
        // 0x00438857: sar ecx, 5
        ".byte 0xc1,0xf9,0x05\n\t"
        ".Lreserve_438810_43885a: \n\t"
        // 0x0043885A: cmp ecx, eax
        ".byte 0x3b,0xc8\n\t"
        // 0x0043885C: jae 0x4388db
        ".byte 0x73\n\t"
        ".byte .Lreserve_438810_4388db - . - 1\n\t"
        // 0x0043885E: shl eax, 5
        ".byte 0xc1,0xe0,0x05\n\t"
        // 0x00438861: push 0x890f10
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(stlPoolTag, +0x0, 0x00890f10) "\n\t"
        // 0x00438866: push eax
        ".byte 0x50\n\t"
        // 0x00438867: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x0043886C: mov dword ptr [ebp - 0x14], eax
        ".byte 0x89,0x45,0xec\n\t"
        // 0x0043886F: call 0x5d29d0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6105552) " - . - 4\n\t"
        // 0x00438874: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x00438877: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x0043887A: push edx
        ".byte 0x52\n\t"
        // 0x0043887B: mov ebx, eax
        ".byte 0x8b,0xd8\n\t"
        // 0x0043887D: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x00438880: push esi
        ".byte 0x56\n\t"
        // 0x00438881: push ebx
        ".byte 0x53\n\t"
        // 0x00438882: push eax
        ".byte 0x50\n\t"
        // 0x00438883: push ecx
        ".byte 0x51\n\t"
        // 0x00438884: mov dword ptr [ebp - 0x18], ebx
        ".byte 0x89,0x5d,0xe8\n\t"
        // 0x00438887: mov dword ptr [ebp - 4], edi
        ".byte 0x89,0x7d,0xfc\n\t"
        // 0x0043888A: call 0x41e220
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4317728) " - . - 4\n\t"
        // 0x0043888F: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x00438892: add esp, 0x14
        ".byte 0x83,0xc4,0x14\n\t"
        // 0x00438895: cmp eax, edi
        ".byte 0x3b,0xc7\n\t"
        // 0x00438897: mov dword ptr [ebp - 4], 0xffffffff
        ".byte 0xc7,0x45,0xfc,0xff,0xff,0xff,0xff\n\t"
        // 0x0043889E: je 0x4388a8
        ".byte 0x74\n\t"
        ".byte .Lreserve_438810_4388a8 - . - 1\n\t"
        // 0x004388A0: mov edi, dword ptr [esi + 8]
        ".byte 0x8b,0x7e,0x08\n\t"
        // 0x004388A3: sub edi, eax
        ".byte 0x2b,0xf8\n\t"
        // 0x004388A5: sar edi, 5
        ".byte 0xc1,0xff,0x05\n\t"
        ".Lreserve_438810_4388a8: \n\t"
        // 0x004388A8: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x004388AA: je 0x4388c8
        ".byte 0x74\n\t"
        ".byte .Lreserve_438810_4388c8 - . - 1\n\t"
        // 0x004388AC: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x004388AF: sub ecx, eax
        ".byte 0x2b,0xc8\n\t"
        // 0x004388B1: sar ecx, 5
        ".byte 0xc1,0xf9,0x05\n\t"
        // 0x004388B4: push 0x890f10
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(stlPoolTag, +0x0, 0x00890f10) "\n\t"
        // 0x004388B9: shl ecx, 5
        ".byte 0xc1,0xe1,0x05\n\t"
        // 0x004388BC: push ecx
        ".byte 0x51\n\t"
        // 0x004388BD: push eax
        ".byte 0x50\n\t"
        // 0x004388BE: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x004388C3: call 0x5d0370
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6095728) " - . - 4\n\t"
        ".Lreserve_438810_4388c8: \n\t"
        // 0x004388C8: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x004388CB: add edx, ebx
        ".byte 0x03,0xd3\n\t"
        // 0x004388CD: shl edi, 5
        ".byte 0xc1,0xe7,0x05\n\t"
        // 0x004388D0: add edi, ebx
        ".byte 0x03,0xfb\n\t"
        // 0x004388D2: mov dword ptr [esi + 0xc], edx
        ".byte 0x89,0x56,0x0c\n\t"
        // 0x004388D5: mov dword ptr [esi + 8], edi
        ".byte 0x89,0x7e,0x08\n\t"
        // 0x004388D8: mov dword ptr [esi + 4], ebx
        ".byte 0x89,0x5e,0x04\n\t"
        ".Lreserve_438810_4388db: \n\t"
        // 0x004388DB: mov ecx, dword ptr [ebp - 0xc]
        ".byte 0x8b,0x4d,0xf4\n\t"
        // 0x004388DE: pop edi
        ".byte 0x5f\n\t"
        // 0x004388DF: pop esi
        ".byte 0x5e\n\t"
        // 0x004388E0: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x004388E7: pop ebx
        ".byte 0x5b\n\t"
        // 0x004388E8: mov esp, ebp
        ".byte 0x8b,0xe5\n\t"
        // 0x004388EA: pop ebp
        ".byte 0x5d\n\t"
        // 0x004388EB: ret 4
        ".byte 0xc2,0x04,0x00\n\t"
        NFS_ASM_ENTRY(4425966)
        // 0x004388EE: mov eax, dword ptr [ebp + 8]
        ".byte 0x8b,0x45,0x08\n\t"
        // 0x004388F1: mov ecx, dword ptr [ebp - 0x18]
        ".byte 0x8b,0x4d,0xe8\n\t"
        // 0x004388F4: push eax
        ".byte 0x50\n\t"
        // 0x004388F5: push ecx
        ".byte 0x51\n\t"
        // 0x004388F6: mov ecx, dword ptr [ebp - 0x1c]
        ".byte 0x8b,0x4d,0xe4\n\t"
        // 0x004388F9: call 0x40c730
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4245296) " - . - 4\n\t"
        // 0x004388FE: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x00438900: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x00438902: call 0x7c56b0
        ".byte 0xe8\n\t"
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        // 0x00438907: trap if the exception raiser unexpectedly returns.
        ".byte 0xcc\n\t"
        NFS_ASM_ENTRY(8817920)
        // 0x00868D00: mov eax, 0x8ca924
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008CA924, +0x0, 0x008ca924) "\n\t"
        // 0x00868D05: jmp 0x7c4cd0
        ".byte 0xe9\n\t"
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
void NFS_THISCALL Reserve_438b20([[maybe_unused]] void* vector,
                                [[maybe_unused]] unsigned count) {
    // Keep the native state-0 fresh-buffer catch, saved formals and publications.
    // Lower allocation/copy/free providers retain their existing defenses.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x00438B20: push ebp
        ".byte 0x55\n\t"
        // 0x00438B21: mov ebp, esp
        ".byte 0x8b,0xec\n\t"
        // 0x00438B23: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x00438B25: push 0x868d30
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8817968) "\n\t"
        // 0x00438B2A: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x00438B30: push eax
        ".byte 0x50\n\t"
        // 0x00438B31: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x00438B38: sub esp, 0xc
        ".byte 0x83,0xec,0x0c\n\t"
        // 0x00438B3B: push ebx
        ".byte 0x53\n\t"
        // 0x00438B3C: mov ebx, dword ptr [ebp + 8]
        ".byte 0x8b,0x5d,0x08\n\t"
        // 0x00438B3F: cmp ebx, 0x15555555
        ".byte 0x81,0xfb,0x55,0x55,0x55,0x15\n\t"
        // 0x00438B45: push esi
        ".byte 0x56\n\t"
        // 0x00438B46: push edi
        ".byte 0x57\n\t"
        // 0x00438B47: mov esi, ecx
        ".byte 0x8b,0xf1\n\t"
        // 0x00438B49: mov dword ptr [ebp - 0x10], esp
        ".byte 0x89,0x65,0xf0\n\t"
        // 0x00438B4C: mov dword ptr [ebp - 0x18], esi
        ".byte 0x89,0x75,0xe8\n\t"
        // 0x00438B4F: jbe 0x438b56
        ".byte 0x76\n\t"
        ".byte .Lreserve_438b20_438b56 - . - 1\n\t"
        // 0x00438B51: call 0x435c00
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4414464) " - . - 4\n\t"
        ".Lreserve_438b20_438b56: \n\t"
        // 0x00438B56: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x00438B59: xor edi, edi
        ".byte 0x33,0xff\n\t"
        // 0x00438B5B: cmp eax, edi
        ".byte 0x3b,0xc7\n\t"
        // 0x00438B5D: jne 0x438b63
        ".byte 0x75\n\t"
        ".byte .Lreserve_438b20_438b63 - . - 1\n\t"
        // 0x00438B5F: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x00438B61: jmp 0x438b78
        ".byte 0xeb\n\t"
        ".byte .Lreserve_438b20_438b78 - . - 1\n\t"
        ".Lreserve_438b20_438b63: \n\t"
        // 0x00438B63: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x00438B66: sub ecx, eax
        ".byte 0x2b,0xc8\n\t"
        // 0x00438B68: mov eax, 0x2aaaaaab
        ".byte 0xb8,0xab,0xaa,0xaa,0x2a\n\t"
        // 0x00438B6D: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x00438B6F: sar edx, 1
        ".byte 0xd1,0xfa\n\t"
        // 0x00438B71: mov eax, edx
        ".byte 0x8b,0xc2\n\t"
        // 0x00438B73: shr eax, 0x1f
        ".byte 0xc1,0xe8,0x1f\n\t"
        // 0x00438B76: add eax, edx
        ".byte 0x03,0xc2\n\t"
        ".Lreserve_438b20_438b78: \n\t"
        // 0x00438B78: cmp eax, ebx
        ".byte 0x3b,0xc3\n\t"
        // 0x00438B7A: jae 0x438c25
        ".byte 0x0f,0x83\n\t"
        ".long .Lreserve_438b20_438c25 - . - 4\n\t"
        // 0x00438B80: cmp ebx, edi
        ".byte 0x3b,0xdf\n\t"
        // 0x00438B82: je 0x438b9b
        ".byte 0x74\n\t"
        ".byte .Lreserve_438b20_438b9b - . - 1\n\t"
        // 0x00438B84: lea eax, [ebx + ebx*2]
        ".byte 0x8d,0x04,0x5b\n\t"
        // 0x00438B87: push edi
        ".byte 0x57\n\t"
        // 0x00438B88: shl eax, 2
        ".byte 0xc1,0xe0,0x02\n\t"
        // 0x00438B8B: push eax
        ".byte 0x50\n\t"
        // 0x00438B8C: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x00438B91: call 0x5d29d0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6105552) " - . - 4\n\t"
        // 0x00438B96: mov dword ptr [ebp - 0x14], eax
        ".byte 0x89,0x45,0xec\n\t"
        // 0x00438B99: jmp 0x438b9e
        ".byte 0xeb\n\t"
        ".byte .Lreserve_438b20_438b9e - . - 1\n\t"
        ".Lreserve_438b20_438b9b: \n\t"
        // 0x00438B9B: mov dword ptr [ebp - 0x14], edi
        ".byte 0x89,0x7d,0xec\n\t"
        ".Lreserve_438b20_438b9e: \n\t"
        // 0x00438B9E: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x00438BA1: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x00438BA4: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x00438BA7: push edx
        ".byte 0x52\n\t"
        // 0x00438BA8: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x00438BAB: push esi
        ".byte 0x56\n\t"
        // 0x00438BAC: push edx
        ".byte 0x52\n\t"
        // 0x00438BAD: push eax
        ".byte 0x50\n\t"
        // 0x00438BAE: push ecx
        ".byte 0x51\n\t"
        // 0x00438BAF: mov dword ptr [ebp - 4], edi
        ".byte 0x89,0x7d,0xfc\n\t"
        // 0x00438BB2: call 0x41e2b0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4317872) " - . - 4\n\t"
        // 0x00438BB7: mov ebx, dword ptr [esi + 4]
        ".byte 0x8b,0x5e,0x04\n\t"
        // 0x00438BBA: add esp, 0x14
        ".byte 0x83,0xc4,0x14\n\t"
        // 0x00438BBD: cmp ebx, edi
        ".byte 0x3b,0xdf\n\t"
        // 0x00438BBF: mov dword ptr [ebp - 4], 0xffffffff
        ".byte 0xc7,0x45,0xfc,0xff,0xff,0xff,0xff\n\t"
        // 0x00438BC6: je 0x438bdd
        ".byte 0x74\n\t"
        ".byte .Lreserve_438b20_438bdd - . - 1\n\t"
        // 0x00438BC8: mov ecx, dword ptr [esi + 8]
        ".byte 0x8b,0x4e,0x08\n\t"
        // 0x00438BCB: sub ecx, ebx
        ".byte 0x2b,0xcb\n\t"
        // 0x00438BCD: mov eax, 0x2aaaaaab
        ".byte 0xb8,0xab,0xaa,0xaa,0x2a\n\t"
        // 0x00438BD2: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x00438BD4: sar edx, 1
        ".byte 0xd1,0xfa\n\t"
        // 0x00438BD6: mov edi, edx
        ".byte 0x8b,0xfa\n\t"
        // 0x00438BD8: shr edi, 0x1f
        ".byte 0xc1,0xef,0x1f\n\t"
        // 0x00438BDB: add edi, edx
        ".byte 0x03,0xfa\n\t"
        ".Lreserve_438b20_438bdd: \n\t"
        // 0x00438BDD: test ebx, ebx
        ".byte 0x85,0xdb\n\t"
        // 0x00438BDF: je 0x438c0a
        ".byte 0x74\n\t"
        ".byte .Lreserve_438b20_438c0a - . - 1\n\t"
        // 0x00438BE1: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x00438BE4: sub ecx, ebx
        ".byte 0x2b,0xcb\n\t"
        // 0x00438BE6: mov eax, 0x2aaaaaab
        ".byte 0xb8,0xab,0xaa,0xaa,0x2a\n\t"
        // 0x00438BEB: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x00438BED: sar edx, 1
        ".byte 0xd1,0xfa\n\t"
        // 0x00438BEF: mov eax, edx
        ".byte 0x8b,0xc2\n\t"
        // 0x00438BF1: shr eax, 0x1f
        ".byte 0xc1,0xe8,0x1f\n\t"
        // 0x00438BF4: add eax, edx
        ".byte 0x03,0xc2\n\t"
        // 0x00438BF6: lea eax, [eax + eax*2]
        ".byte 0x8d,0x04,0x40\n\t"
        // 0x00438BF9: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x00438BFB: shl eax, 2
        ".byte 0xc1,0xe0,0x02\n\t"
        // 0x00438BFE: push eax
        ".byte 0x50\n\t"
        // 0x00438BFF: push ebx
        ".byte 0x53\n\t"
        // 0x00438C00: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x00438C05: call 0x5d0370
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6095728) " - . - 4\n\t"
        ".Lreserve_438b20_438c0a: \n\t"
        // 0x00438C0A: mov eax, dword ptr [ebp + 8]
        ".byte 0x8b,0x45,0x08\n\t"
        // 0x00438C0D: lea ecx, [eax + eax*2]
        ".byte 0x8d,0x0c,0x40\n\t"
        // 0x00438C10: mov eax, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x45,0xec\n\t"
        // 0x00438C13: lea edx, [eax + ecx*4]
        ".byte 0x8d,0x14,0x88\n\t"
        // 0x00438C16: lea ecx, [edi + edi*2]
        ".byte 0x8d,0x0c,0x7f\n\t"
        // 0x00438C19: mov dword ptr [esi + 0xc], edx
        ".byte 0x89,0x56,0x0c\n\t"
        // 0x00438C1C: lea edx, [eax + ecx*4]
        ".byte 0x8d,0x14,0x88\n\t"
        // 0x00438C1F: mov dword ptr [esi + 8], edx
        ".byte 0x89,0x56,0x08\n\t"
        // 0x00438C22: mov dword ptr [esi + 4], eax
        ".byte 0x89,0x46,0x04\n\t"
        ".Lreserve_438b20_438c25: \n\t"
        // 0x00438C25: mov ecx, dword ptr [ebp - 0xc]
        ".byte 0x8b,0x4d,0xf4\n\t"
        // 0x00438C28: pop edi
        ".byte 0x5f\n\t"
        // 0x00438C29: pop esi
        ".byte 0x5e\n\t"
        // 0x00438C2A: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x00438C31: pop ebx
        ".byte 0x5b\n\t"
        // 0x00438C32: mov esp, ebp
        ".byte 0x8b,0xe5\n\t"
        // 0x00438C34: pop ebp
        ".byte 0x5d\n\t"
        // 0x00438C35: ret 4
        ".byte 0xc2,0x04,0x00\n\t"
        NFS_ASM_ENTRY(4426808)
        // 0x00438C38: mov eax, dword ptr [ebp + 8]
        ".byte 0x8b,0x45,0x08\n\t"
        // 0x00438C3B: mov ecx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x4d,0xec\n\t"
        // 0x00438C3E: push eax
        ".byte 0x50\n\t"
        // 0x00438C3F: push ecx
        ".byte 0x51\n\t"
        // 0x00438C40: mov ecx, dword ptr [ebp - 0x18]
        ".byte 0x8b,0x4d,0xe8\n\t"
        // 0x00438C43: call 0x40ca10
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4246032) " - . - 4\n\t"
        // 0x00438C48: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x00438C4A: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x00438C4C: call 0x7c56b0
        ".byte 0xe8\n\t"
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        // 0x00438C51: trap if the exception raiser unexpectedly returns.
        ".byte 0xcc\n\t"
        NFS_ASM_ENTRY(8817968)
        // 0x00868D30: mov eax, 0x8caa14
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008CAA14, +0x0, 0x008caa14) "\n\t"
        // 0x00868D35: jmp 0x7c4cd0
        ".byte 0xe9\n\t"
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
void NFS_THISCALL Reserve_438c60([[maybe_unused]] void* vector,
                                [[maybe_unused]] unsigned count) {
    // Keep the native state-0 fresh-buffer catch, saved formals and publications.
    // Lower allocation/copy/free providers retain their existing defenses.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x00438C60: push ebp
        ".byte 0x55\n\t"
        // 0x00438C61: mov ebp, esp
        ".byte 0x8b,0xec\n\t"
        // 0x00438C63: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x00438C65: push 0x868d40
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8817984) "\n\t"
        // 0x00438C6A: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x00438C70: push eax
        ".byte 0x50\n\t"
        // 0x00438C71: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x00438C78: sub esp, 0xc
        ".byte 0x83,0xec,0x0c\n\t"
        // 0x00438C7B: push ebx
        ".byte 0x53\n\t"
        // 0x00438C7C: mov ebx, dword ptr [ebp + 8]
        ".byte 0x8b,0x5d,0x08\n\t"
        // 0x00438C7F: cmp ebx, 0x9249249
        ".byte 0x81,0xfb,0x49,0x92,0x24,0x09\n\t"
        // 0x00438C85: push esi
        ".byte 0x56\n\t"
        // 0x00438C86: push edi
        ".byte 0x57\n\t"
        // 0x00438C87: mov esi, ecx
        ".byte 0x8b,0xf1\n\t"
        // 0x00438C89: mov dword ptr [ebp - 0x10], esp
        ".byte 0x89,0x65,0xf0\n\t"
        // 0x00438C8C: mov dword ptr [ebp - 0x18], esi
        ".byte 0x89,0x75,0xe8\n\t"
        // 0x00438C8F: jbe 0x438c96
        ".byte 0x76\n\t"
        ".byte .Lreserve_438c60_438c96 - . - 1\n\t"
        // 0x00438C91: call 0x435c70
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4414576) " - . - 4\n\t"
        ".Lreserve_438c60_438c96: \n\t"
        // 0x00438C96: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x00438C99: xor edi, edi
        ".byte 0x33,0xff\n\t"
        // 0x00438C9B: cmp eax, edi
        ".byte 0x3b,0xc7\n\t"
        // 0x00438C9D: jne 0x438ca3
        ".byte 0x75\n\t"
        ".byte .Lreserve_438c60_438ca3 - . - 1\n\t"
        // 0x00438C9F: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x00438CA1: jmp 0x438cbb
        ".byte 0xeb\n\t"
        ".byte .Lreserve_438c60_438cbb - . - 1\n\t"
        ".Lreserve_438c60_438ca3: \n\t"
        // 0x00438CA3: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x00438CA6: sub ecx, eax
        ".byte 0x2b,0xc8\n\t"
        // 0x00438CA8: mov eax, 0x92492493
        ".byte 0xb8,0x93,0x24,0x49,0x92\n\t"
        // 0x00438CAD: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x00438CAF: add edx, ecx
        ".byte 0x03,0xd1\n\t"
        // 0x00438CB1: sar edx, 4
        ".byte 0xc1,0xfa,0x04\n\t"
        // 0x00438CB4: mov eax, edx
        ".byte 0x8b,0xc2\n\t"
        // 0x00438CB6: shr eax, 0x1f
        ".byte 0xc1,0xe8,0x1f\n\t"
        // 0x00438CB9: add eax, edx
        ".byte 0x03,0xc2\n\t"
        ".Lreserve_438c60_438cbb: \n\t"
        // 0x00438CBB: cmp eax, ebx
        ".byte 0x3b,0xc3\n\t"
        // 0x00438CBD: jae 0x438d66
        ".byte 0x0f,0x83\n\t"
        ".long .Lreserve_438c60_438d66 - . - 4\n\t"
        // 0x00438CC3: cmp ebx, edi
        ".byte 0x3b,0xdf\n\t"
        // 0x00438CC5: je 0x438cdb
        ".byte 0x74\n\t"
        ".byte .Lreserve_438c60_438cdb - . - 1\n\t"
        // 0x00438CC7: imul ebx, ebx, 0x1c
        ".byte 0x6b,0xdb,0x1c\n\t"
        // 0x00438CCA: push edi
        ".byte 0x57\n\t"
        // 0x00438CCB: push ebx
        ".byte 0x53\n\t"
        // 0x00438CCC: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x00438CD1: call 0x5d29d0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6105552) " - . - 4\n\t"
        // 0x00438CD6: mov dword ptr [ebp - 0x14], eax
        ".byte 0x89,0x45,0xec\n\t"
        // 0x00438CD9: jmp 0x438cde
        ".byte 0xeb\n\t"
        ".byte .Lreserve_438c60_438cde - . - 1\n\t"
        ".Lreserve_438c60_438cdb: \n\t"
        // 0x00438CDB: mov dword ptr [ebp - 0x14], edi
        ".byte 0x89,0x7d,0xec\n\t"
        ".Lreserve_438c60_438cde: \n\t"
        // 0x00438CDE: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x00438CE1: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x00438CE4: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x00438CE7: push edx
        ".byte 0x52\n\t"
        // 0x00438CE8: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x00438CEB: push esi
        ".byte 0x56\n\t"
        // 0x00438CEC: push edx
        ".byte 0x52\n\t"
        // 0x00438CED: push eax
        ".byte 0x50\n\t"
        // 0x00438CEE: push ecx
        ".byte 0x51\n\t"
        // 0x00438CEF: mov dword ptr [ebp - 4], edi
        ".byte 0x89,0x7d,0xfc\n\t"
        // 0x00438CF2: call 0x425e20
        ".byte 0xe8\n\t"
        ".long %c[copyRecords] - . - 4\n\t"
        // 0x00438CF7: mov ebx, dword ptr [esi + 4]
        ".byte 0x8b,0x5e,0x04\n\t"
        // 0x00438CFA: add esp, 0x14
        ".byte 0x83,0xc4,0x14\n\t"
        // 0x00438CFD: cmp ebx, edi
        ".byte 0x3b,0xdf\n\t"
        // 0x00438CFF: mov dword ptr [ebp - 4], 0xffffffff
        ".byte 0xc7,0x45,0xfc,0xff,0xff,0xff,0xff\n\t"
        // 0x00438D06: je 0x438d20
        ".byte 0x74\n\t"
        ".byte .Lreserve_438c60_438d20 - . - 1\n\t"
        // 0x00438D08: mov ecx, dword ptr [esi + 8]
        ".byte 0x8b,0x4e,0x08\n\t"
        // 0x00438D0B: sub ecx, ebx
        ".byte 0x2b,0xcb\n\t"
        // 0x00438D0D: mov eax, 0x92492493
        ".byte 0xb8,0x93,0x24,0x49,0x92\n\t"
        // 0x00438D12: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x00438D14: add edx, ecx
        ".byte 0x03,0xd1\n\t"
        // 0x00438D16: sar edx, 4
        ".byte 0xc1,0xfa,0x04\n\t"
        // 0x00438D19: mov edi, edx
        ".byte 0x8b,0xfa\n\t"
        // 0x00438D1B: shr edi, 0x1f
        ".byte 0xc1,0xef,0x1f\n\t"
        // 0x00438D1E: add edi, edx
        ".byte 0x03,0xfa\n\t"
        ".Lreserve_438c60_438d20: \n\t"
        // 0x00438D20: test ebx, ebx
        ".byte 0x85,0xdb\n\t"
        // 0x00438D22: je 0x438d4d
        ".byte 0x74\n\t"
        ".byte .Lreserve_438c60_438d4d - . - 1\n\t"
        // 0x00438D24: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x00438D27: sub ecx, ebx
        ".byte 0x2b,0xcb\n\t"
        // 0x00438D29: mov eax, 0x92492493
        ".byte 0xb8,0x93,0x24,0x49,0x92\n\t"
        // 0x00438D2E: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x00438D30: add edx, ecx
        ".byte 0x03,0xd1\n\t"
        // 0x00438D32: sar edx, 4
        ".byte 0xc1,0xfa,0x04\n\t"
        // 0x00438D35: mov eax, edx
        ".byte 0x8b,0xc2\n\t"
        // 0x00438D37: shr eax, 0x1f
        ".byte 0xc1,0xe8,0x1f\n\t"
        // 0x00438D3A: add eax, edx
        ".byte 0x03,0xc2\n\t"
        // 0x00438D3C: imul eax, eax, 0x1c
        ".byte 0x6b,0xc0,0x1c\n\t"
        // 0x00438D3F: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x00438D41: push eax
        ".byte 0x50\n\t"
        // 0x00438D42: push ebx
        ".byte 0x53\n\t"
        // 0x00438D43: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x00438D48: call 0x5d0370
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6095728) " - . - 4\n\t"
        ".Lreserve_438c60_438d4d: \n\t"
        // 0x00438D4D: mov eax, dword ptr [ebp + 8]
        ".byte 0x8b,0x45,0x08\n\t"
        // 0x00438D50: imul edi, edi, 0x1c
        ".byte 0x6b,0xff,0x1c\n\t"
        // 0x00438D53: mov ecx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x4d,0xec\n\t"
        // 0x00438D56: imul eax, eax, 0x1c
        ".byte 0x6b,0xc0,0x1c\n\t"
        // 0x00438D59: add eax, ecx
        ".byte 0x03,0xc1\n\t"
        // 0x00438D5B: add edi, ecx
        ".byte 0x03,0xf9\n\t"
        // 0x00438D5D: mov dword ptr [esi + 0xc], eax
        ".byte 0x89,0x46,0x0c\n\t"
        // 0x00438D60: mov dword ptr [esi + 8], edi
        ".byte 0x89,0x7e,0x08\n\t"
        // 0x00438D63: mov dword ptr [esi + 4], ecx
        ".byte 0x89,0x4e,0x04\n\t"
        ".Lreserve_438c60_438d66: \n\t"
        // 0x00438D66: mov ecx, dword ptr [ebp - 0xc]
        ".byte 0x8b,0x4d,0xf4\n\t"
        // 0x00438D69: pop edi
        ".byte 0x5f\n\t"
        // 0x00438D6A: pop esi
        ".byte 0x5e\n\t"
        // 0x00438D6B: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x00438D72: pop ebx
        ".byte 0x5b\n\t"
        // 0x00438D73: mov esp, ebp
        ".byte 0x8b,0xe5\n\t"
        // 0x00438D75: pop ebp
        ".byte 0x5d\n\t"
        // 0x00438D76: ret 4
        ".byte 0xc2,0x04,0x00\n\t"
        NFS_ASM_ENTRY(4427129)
        // 0x00438D79: mov ecx, dword ptr [ebp + 8]
        ".byte 0x8b,0x4d,0x08\n\t"
        // 0x00438D7C: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x00438D7F: push ecx
        ".byte 0x51\n\t"
        // 0x00438D80: mov ecx, dword ptr [ebp - 0x18]
        ".byte 0x8b,0x4d,0xe8\n\t"
        // 0x00438D83: push edx
        ".byte 0x52\n\t"
        // 0x00438D84: call 0x40cac0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4246208) " - . - 4\n\t"
        // 0x00438D89: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x00438D8B: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x00438D8D: call 0x7c56b0
        ".byte 0xe8\n\t"
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        // 0x00438D92: trap if the exception raiser unexpectedly returns.
        ".byte 0xcc\n\t"
        NFS_ASM_ENTRY(8817984)
        // 0x00868D40: mov eax, 0x8caa64
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008CAA64, +0x0, 0x008caa64) "\n\t"
        // 0x00868D45: jmp 0x7c4cd0
        ".byte 0xe9\n\t"
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        : [copyRecords] "i"(&::nfs::containers::WordRecordRange<7>::CopyForward)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
void NFS_THISCALL Reserve_438fa0([[maybe_unused]] void* vector,
                                [[maybe_unused]] unsigned count) {
    // Keep the native state-0 fresh-buffer catch, saved formals and publications.
    // Lower allocation/copy/free providers retain their existing defenses.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x00438FA0: push ebp
        ".byte 0x55\n\t"
        // 0x00438FA1: mov ebp, esp
        ".byte 0x8b,0xec\n\t"
        // 0x00438FA3: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x00438FA5: push 0x868d70
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8818032) "\n\t"
        // 0x00438FAA: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x00438FB0: push eax
        ".byte 0x50\n\t"
        // 0x00438FB1: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x00438FB8: sub esp, 0xc
        ".byte 0x83,0xec,0x0c\n\t"
        // 0x00438FBB: push ebx
        ".byte 0x53\n\t"
        // 0x00438FBC: mov ebx, dword ptr [ebp + 8]
        ".byte 0x8b,0x5d,0x08\n\t"
        // 0x00438FBF: cmp ebx, 0x15555555
        ".byte 0x81,0xfb,0x55,0x55,0x55,0x15\n\t"
        // 0x00438FC5: push esi
        ".byte 0x56\n\t"
        // 0x00438FC6: push edi
        ".byte 0x57\n\t"
        // 0x00438FC7: mov esi, ecx
        ".byte 0x8b,0xf1\n\t"
        // 0x00438FC9: mov dword ptr [ebp - 0x10], esp
        ".byte 0x89,0x65,0xf0\n\t"
        // 0x00438FCC: mov dword ptr [ebp - 0x18], esi
        ".byte 0x89,0x75,0xe8\n\t"
        // 0x00438FCF: jbe 0x438fd6
        ".byte 0x76\n\t"
        ".byte .Lreserve_438fa0_438fd6 - . - 1\n\t"
        // 0x00438FD1: call 0x435dc0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4414912) " - . - 4\n\t"
        ".Lreserve_438fa0_438fd6: \n\t"
        // 0x00438FD6: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x00438FD9: xor edi, edi
        ".byte 0x33,0xff\n\t"
        // 0x00438FDB: cmp eax, edi
        ".byte 0x3b,0xc7\n\t"
        // 0x00438FDD: jne 0x438fe3
        ".byte 0x75\n\t"
        ".byte .Lreserve_438fa0_438fe3 - . - 1\n\t"
        // 0x00438FDF: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x00438FE1: jmp 0x438ff8
        ".byte 0xeb\n\t"
        ".byte .Lreserve_438fa0_438ff8 - . - 1\n\t"
        ".Lreserve_438fa0_438fe3: \n\t"
        // 0x00438FE3: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x00438FE6: sub ecx, eax
        ".byte 0x2b,0xc8\n\t"
        // 0x00438FE8: mov eax, 0x2aaaaaab
        ".byte 0xb8,0xab,0xaa,0xaa,0x2a\n\t"
        // 0x00438FED: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x00438FEF: sar edx, 1
        ".byte 0xd1,0xfa\n\t"
        // 0x00438FF1: mov eax, edx
        ".byte 0x8b,0xc2\n\t"
        // 0x00438FF3: shr eax, 0x1f
        ".byte 0xc1,0xe8,0x1f\n\t"
        // 0x00438FF6: add eax, edx
        ".byte 0x03,0xc2\n\t"
        ".Lreserve_438fa0_438ff8: \n\t"
        // 0x00438FF8: cmp eax, ebx
        ".byte 0x3b,0xc3\n\t"
        // 0x00438FFA: jae 0x4390a5
        ".byte 0x0f,0x83\n\t"
        ".long .Lreserve_438fa0_4390a5 - . - 4\n\t"
        // 0x00439000: cmp ebx, edi
        ".byte 0x3b,0xdf\n\t"
        // 0x00439002: je 0x43901b
        ".byte 0x74\n\t"
        ".byte .Lreserve_438fa0_43901b - . - 1\n\t"
        // 0x00439004: lea eax, [ebx + ebx*2]
        ".byte 0x8d,0x04,0x5b\n\t"
        // 0x00439007: push edi
        ".byte 0x57\n\t"
        // 0x00439008: shl eax, 2
        ".byte 0xc1,0xe0,0x02\n\t"
        // 0x0043900B: push eax
        ".byte 0x50\n\t"
        // 0x0043900C: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x00439011: call 0x5d29d0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6105552) " - . - 4\n\t"
        // 0x00439016: mov dword ptr [ebp - 0x14], eax
        ".byte 0x89,0x45,0xec\n\t"
        // 0x00439019: jmp 0x43901e
        ".byte 0xeb\n\t"
        ".byte .Lreserve_438fa0_43901e - . - 1\n\t"
        ".Lreserve_438fa0_43901b: \n\t"
        // 0x0043901B: mov dword ptr [ebp - 0x14], edi
        ".byte 0x89,0x7d,0xec\n\t"
        ".Lreserve_438fa0_43901e: \n\t"
        // 0x0043901E: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x00439021: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x00439024: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x00439027: push edx
        ".byte 0x52\n\t"
        // 0x00439028: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x0043902B: push esi
        ".byte 0x56\n\t"
        // 0x0043902C: push edx
        ".byte 0x52\n\t"
        // 0x0043902D: push eax
        ".byte 0x50\n\t"
        // 0x0043902E: push ecx
        ".byte 0x51\n\t"
        // 0x0043902F: mov dword ptr [ebp - 4], edi
        ".byte 0x89,0x7d,0xfc\n\t"
        // 0x00439032: call 0x425ee0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4349664) " - . - 4\n\t"
        // 0x00439037: mov ebx, dword ptr [esi + 4]
        ".byte 0x8b,0x5e,0x04\n\t"
        // 0x0043903A: add esp, 0x14
        ".byte 0x83,0xc4,0x14\n\t"
        // 0x0043903D: cmp ebx, edi
        ".byte 0x3b,0xdf\n\t"
        // 0x0043903F: mov dword ptr [ebp - 4], 0xffffffff
        ".byte 0xc7,0x45,0xfc,0xff,0xff,0xff,0xff\n\t"
        // 0x00439046: je 0x43905d
        ".byte 0x74\n\t"
        ".byte .Lreserve_438fa0_43905d - . - 1\n\t"
        // 0x00439048: mov ecx, dword ptr [esi + 8]
        ".byte 0x8b,0x4e,0x08\n\t"
        // 0x0043904B: sub ecx, ebx
        ".byte 0x2b,0xcb\n\t"
        // 0x0043904D: mov eax, 0x2aaaaaab
        ".byte 0xb8,0xab,0xaa,0xaa,0x2a\n\t"
        // 0x00439052: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x00439054: sar edx, 1
        ".byte 0xd1,0xfa\n\t"
        // 0x00439056: mov edi, edx
        ".byte 0x8b,0xfa\n\t"
        // 0x00439058: shr edi, 0x1f
        ".byte 0xc1,0xef,0x1f\n\t"
        // 0x0043905B: add edi, edx
        ".byte 0x03,0xfa\n\t"
        ".Lreserve_438fa0_43905d: \n\t"
        // 0x0043905D: test ebx, ebx
        ".byte 0x85,0xdb\n\t"
        // 0x0043905F: je 0x43908a
        ".byte 0x74\n\t"
        ".byte .Lreserve_438fa0_43908a - . - 1\n\t"
        // 0x00439061: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x00439064: sub ecx, ebx
        ".byte 0x2b,0xcb\n\t"
        // 0x00439066: mov eax, 0x2aaaaaab
        ".byte 0xb8,0xab,0xaa,0xaa,0x2a\n\t"
        // 0x0043906B: imul ecx
        ".byte 0xf7,0xe9\n\t"
        // 0x0043906D: sar edx, 1
        ".byte 0xd1,0xfa\n\t"
        // 0x0043906F: mov eax, edx
        ".byte 0x8b,0xc2\n\t"
        // 0x00439071: shr eax, 0x1f
        ".byte 0xc1,0xe8,0x1f\n\t"
        // 0x00439074: add eax, edx
        ".byte 0x03,0xc2\n\t"
        // 0x00439076: lea eax, [eax + eax*2]
        ".byte 0x8d,0x04,0x40\n\t"
        // 0x00439079: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x0043907B: shl eax, 2
        ".byte 0xc1,0xe0,0x02\n\t"
        // 0x0043907E: push eax
        ".byte 0x50\n\t"
        // 0x0043907F: push ebx
        ".byte 0x53\n\t"
        // 0x00439080: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x00439085: call 0x5d0370
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6095728) " - . - 4\n\t"
        ".Lreserve_438fa0_43908a: \n\t"
        // 0x0043908A: mov eax, dword ptr [ebp + 8]
        ".byte 0x8b,0x45,0x08\n\t"
        // 0x0043908D: lea ecx, [eax + eax*2]
        ".byte 0x8d,0x0c,0x40\n\t"
        // 0x00439090: mov eax, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x45,0xec\n\t"
        // 0x00439093: lea edx, [eax + ecx*4]
        ".byte 0x8d,0x14,0x88\n\t"
        // 0x00439096: lea ecx, [edi + edi*2]
        ".byte 0x8d,0x0c,0x7f\n\t"
        // 0x00439099: mov dword ptr [esi + 0xc], edx
        ".byte 0x89,0x56,0x0c\n\t"
        // 0x0043909C: lea edx, [eax + ecx*4]
        ".byte 0x8d,0x14,0x88\n\t"
        // 0x0043909F: mov dword ptr [esi + 8], edx
        ".byte 0x89,0x56,0x08\n\t"
        // 0x004390A2: mov dword ptr [esi + 4], eax
        ".byte 0x89,0x46,0x04\n\t"
        ".Lreserve_438fa0_4390a5: \n\t"
        // 0x004390A5: mov ecx, dword ptr [ebp - 0xc]
        ".byte 0x8b,0x4d,0xf4\n\t"
        // 0x004390A8: pop edi
        ".byte 0x5f\n\t"
        // 0x004390A9: pop esi
        ".byte 0x5e\n\t"
        // 0x004390AA: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x004390B1: pop ebx
        ".byte 0x5b\n\t"
        // 0x004390B2: mov esp, ebp
        ".byte 0x8b,0xe5\n\t"
        // 0x004390B4: pop ebp
        ".byte 0x5d\n\t"
        // 0x004390B5: ret 4
        ".byte 0xc2,0x04,0x00\n\t"
        NFS_ASM_ENTRY(4427960)
        // 0x004390B8: mov eax, dword ptr [ebp + 8]
        ".byte 0x8b,0x45,0x08\n\t"
        // 0x004390BB: mov ecx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x4d,0xec\n\t"
        // 0x004390BE: push eax
        ".byte 0x50\n\t"
        // 0x004390BF: push ecx
        ".byte 0x51\n\t"
        // 0x004390C0: mov ecx, dword ptr [ebp - 0x18]
        ".byte 0x8b,0x4d,0xe8\n\t"
        // 0x004390C3: call 0x40cd00
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4246784) " - . - 4\n\t"
        // 0x004390C8: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x004390CA: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x004390CC: call 0x7c56b0
        ".byte 0xe8\n\t"
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        // 0x004390D1: trap if the exception raiser unexpectedly returns.
        ".byte 0xcc\n\t"
        NFS_ASM_ENTRY(8818032)
        // 0x00868D70: mov eax, 0x8cab54
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008CAB54, +0x0, 0x008cab54) "\n\t"
        // 0x00868D75: jmp 0x7c4cd0
        ".byte 0xe9\n\t"
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
void NFS_THISCALL Reserve_5ab070([[maybe_unused]] void* vector,
                                [[maybe_unused]] unsigned count) {
    // Keep the native state-0 fresh-buffer catch, saved formals and publications.
    // Lower allocation/copy/free providers retain their existing defenses.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x005AB070: push ebp
        ".byte 0x55\n\t"
        // 0x005AB071: mov ebp, esp
        ".byte 0x8b,0xec\n\t"
        // 0x005AB073: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x005AB075: push 0x873d40
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8863040) "\n\t"
        // 0x005AB07A: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x005AB080: push eax
        ".byte 0x50\n\t"
        // 0x005AB081: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x005AB088: sub esp, 0x10
        ".byte 0x83,0xec,0x10\n\t"
        // 0x005AB08B: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x005AB08E: cmp edx, 0x3fffffff
        ".byte 0x81,0xfa,0xff,0xff,0xff,0x3f\n\t"
        // 0x005AB094: push ebx
        ".byte 0x53\n\t"
        // 0x005AB095: push esi
        ".byte 0x56\n\t"
        // 0x005AB096: push edi
        ".byte 0x57\n\t"
        // 0x005AB097: mov esi, ecx
        ".byte 0x8b,0xf1\n\t"
        // 0x005AB099: mov dword ptr [ebp - 0x10], esp
        ".byte 0x89,0x65,0xf0\n\t"
        // 0x005AB09C: mov dword ptr [ebp - 0x1c], esi
        ".byte 0x89,0x75,0xe4\n\t"
        // 0x005AB09F: jbe 0x5ab0a6
        ".byte 0x76\n\t"
        ".byte .Lreserve_5ab070_5ab0a6 - . - 1\n\t"
        // 0x005AB0A1: call 0x4ccf20
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(5033760) " - . - 4\n\t"
        ".Lreserve_5ab070_5ab0a6: \n\t"
        // 0x005AB0A6: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x005AB0A9: xor ebx, ebx
        ".byte 0x33,0xdb\n\t"
        // 0x005AB0AB: cmp ecx, ebx
        ".byte 0x3b,0xcb\n\t"
        // 0x005AB0AD: jne 0x5ab0b3
        ".byte 0x75\n\t"
        ".byte .Lreserve_5ab070_5ab0b3 - . - 1\n\t"
        // 0x005AB0AF: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x005AB0B1: jmp 0x5ab0bb
        ".byte 0xeb\n\t"
        ".byte .Lreserve_5ab070_5ab0bb - . - 1\n\t"
        ".Lreserve_5ab070_5ab0b3: \n\t"
        // 0x005AB0B3: mov eax, dword ptr [esi + 0xc]
        ".byte 0x8b,0x46,0x0c\n\t"
        // 0x005AB0B6: sub eax, ecx
        ".byte 0x2b,0xc1\n\t"
        // 0x005AB0B8: sar eax, 2
        ".byte 0xc1,0xf8,0x02\n\t"
        ".Lreserve_5ab070_5ab0bb: \n\t"
        // 0x005AB0BB: cmp eax, edx
        ".byte 0x3b,0xc2\n\t"
        // 0x005AB0BD: jae 0x5ab13e
        ".byte 0x73\n\t"
        ".byte .Lreserve_5ab070_5ab13e - . - 1\n\t"
        // 0x005AB0BF: lea eax, [edx*4]
        ".byte 0x8d,0x04,0x95,0x00,0x00,0x00,0x00\n\t"
        // 0x005AB0C6: push 0x890f10
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(stlPoolTag, +0x0, 0x00890f10) "\n\t"
        // 0x005AB0CB: push eax
        ".byte 0x50\n\t"
        // 0x005AB0CC: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x005AB0D1: mov dword ptr [ebp - 0x14], eax
        ".byte 0x89,0x45,0xec\n\t"
        // 0x005AB0D4: call 0x5d29d0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6105552) " - . - 4\n\t"
        // 0x005AB0D9: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x005AB0DC: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x005AB0DF: push edx
        ".byte 0x52\n\t"
        // 0x005AB0E0: mov edi, eax
        ".byte 0x8b,0xf8\n\t"
        // 0x005AB0E2: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x005AB0E5: push esi
        ".byte 0x56\n\t"
        // 0x005AB0E6: push edi
        ".byte 0x57\n\t"
        // 0x005AB0E7: push eax
        ".byte 0x50\n\t"
        // 0x005AB0E8: push ecx
        ".byte 0x51\n\t"
        // 0x005AB0E9: mov dword ptr [ebp - 0x18], edi
        ".byte 0x89,0x7d,0xe8\n\t"
        // 0x005AB0EC: mov dword ptr [ebp - 4], ebx
        ".byte 0x89,0x5d,0xfc\n\t"
        // 0x005AB0EF: call 0x594930
        ".byte 0xe8\n\t"
        ".long %c[copyWords] - . - 4\n\t"
        // 0x005AB0F4: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x005AB0F7: add esp, 0x14
        ".byte 0x83,0xc4,0x14\n\t"
        // 0x005AB0FA: cmp eax, ebx
        ".byte 0x3b,0xc3\n\t"
        // 0x005AB0FC: mov dword ptr [ebp - 4], 0xffffffff
        ".byte 0xc7,0x45,0xfc,0xff,0xff,0xff,0xff\n\t"
        // 0x005AB103: je 0x5ab10d
        ".byte 0x74\n\t"
        ".byte .Lreserve_5ab070_5ab10d - . - 1\n\t"
        // 0x005AB105: mov ebx, dword ptr [esi + 8]
        ".byte 0x8b,0x5e,0x08\n\t"
        // 0x005AB108: sub ebx, eax
        ".byte 0x2b,0xd8\n\t"
        // 0x005AB10A: sar ebx, 2
        ".byte 0xc1,0xfb,0x02\n\t"
        ".Lreserve_5ab070_5ab10d: \n\t"
        // 0x005AB10D: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x005AB10F: je 0x5ab12d
        ".byte 0x74\n\t"
        ".byte .Lreserve_5ab070_5ab12d - . - 1\n\t"
        // 0x005AB111: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x005AB114: sub ecx, eax
        ".byte 0x2b,0xc8\n\t"
        // 0x005AB116: sar ecx, 2
        ".byte 0xc1,0xf9,0x02\n\t"
        // 0x005AB119: push 0x890f10
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(stlPoolTag, +0x0, 0x00890f10) "\n\t"
        // 0x005AB11E: shl ecx, 2
        ".byte 0xc1,0xe1,0x02\n\t"
        // 0x005AB121: push ecx
        ".byte 0x51\n\t"
        // 0x005AB122: push eax
        ".byte 0x50\n\t"
        // 0x005AB123: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x005AB128: call 0x5d0370
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6095728) " - . - 4\n\t"
        ".Lreserve_5ab070_5ab12d: \n\t"
        // 0x005AB12D: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x005AB130: add edx, edi
        ".byte 0x03,0xd7\n\t"
        // 0x005AB132: lea eax, [edi + ebx*4]
        ".byte 0x8d,0x04,0x9f\n\t"
        // 0x005AB135: mov dword ptr [esi + 0xc], edx
        ".byte 0x89,0x56,0x0c\n\t"
        // 0x005AB138: mov dword ptr [esi + 8], eax
        ".byte 0x89,0x46,0x08\n\t"
        // 0x005AB13B: mov dword ptr [esi + 4], edi
        ".byte 0x89,0x7e,0x04\n\t"
        ".Lreserve_5ab070_5ab13e: \n\t"
        // 0x005AB13E: mov ecx, dword ptr [ebp - 0xc]
        ".byte 0x8b,0x4d,0xf4\n\t"
        // 0x005AB141: pop edi
        ".byte 0x5f\n\t"
        // 0x005AB142: pop esi
        ".byte 0x5e\n\t"
        // 0x005AB143: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x005AB14A: pop ebx
        ".byte 0x5b\n\t"
        // 0x005AB14B: mov esp, ebp
        ".byte 0x8b,0xe5\n\t"
        // 0x005AB14D: pop ebp
        ".byte 0x5d\n\t"
        // 0x005AB14E: ret 4
        ".byte 0xc2,0x04,0x00\n\t"
        NFS_ASM_ENTRY(5943633)
        // 0x005AB151: mov ecx, dword ptr [ebp + 8]
        ".byte 0x8b,0x4d,0x08\n\t"
        // 0x005AB154: mov edx, dword ptr [ebp - 0x18]
        ".byte 0x8b,0x55,0xe8\n\t"
        // 0x005AB157: push ecx
        ".byte 0x51\n\t"
        // 0x005AB158: mov ecx, dword ptr [ebp - 0x1c]
        ".byte 0x8b,0x4d,0xe4\n\t"
        // 0x005AB15B: push edx
        ".byte 0x52\n\t"
        // 0x005AB15C: call 0x4b7280
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(4944512) " - . - 4\n\t"
        // 0x005AB161: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x005AB163: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x005AB165: call 0x7c56b0
        ".byte 0xe8\n\t"
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        // 0x005AB16A: trap if the exception raiser unexpectedly returns.
        ".byte 0xcc\n\t"
        NFS_ASM_ENTRY(8863040)
        // 0x00873D40: mov eax, 0x8d5e8c
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008D5E8C, +0x0, 0x008d5e8c) "\n\t"
        // 0x00873D45: jmp 0x7c4cd0
        ".byte 0xe9\n\t"
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        : [copyWords] "i"(&::nfs::containers::CopyWords)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
void NFS_THISCALL Reserve_5d7260([[maybe_unused]] void* vector,
                                [[maybe_unused]] unsigned count) {
    // Keep the native state-0 fresh-buffer catch, saved formals and publications.
    // Lower allocation/copy/free providers retain their existing defenses.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x005D7260: push ebp
        ".byte 0x55\n\t"
        // 0x005D7261: mov ebp, esp
        ".byte 0x8b,0xec\n\t"
        // 0x005D7263: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x005D7265: push 0x874a90
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8866448) "\n\t"
        // 0x005D726A: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x005D7270: push eax
        ".byte 0x50\n\t"
        // 0x005D7271: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x005D7278: sub esp, 0x10
        ".byte 0x83,0xec,0x10\n\t"
        // 0x005D727B: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x005D727E: cmp edx, 0x1fffffff
        ".byte 0x81,0xfa,0xff,0xff,0xff,0x1f\n\t"
        // 0x005D7284: push ebx
        ".byte 0x53\n\t"
        // 0x005D7285: push esi
        ".byte 0x56\n\t"
        // 0x005D7286: push edi
        ".byte 0x57\n\t"
        // 0x005D7287: mov esi, ecx
        ".byte 0x8b,0xf1\n\t"
        // 0x005D7289: mov dword ptr [ebp - 0x10], esp
        ".byte 0x89,0x65,0xf0\n\t"
        // 0x005D728C: mov dword ptr [ebp - 0x1c], esi
        ".byte 0x89,0x75,0xe4\n\t"
        // 0x005D728F: jbe 0x5d7296
        ".byte 0x76\n\t"
        ".byte .Lreserve_5d7260_5d7296 - . - 1\n\t"
        // 0x005D7291: call 0x5d65a0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6120864) " - . - 4\n\t"
        ".Lreserve_5d7260_5d7296: \n\t"
        // 0x005D7296: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x005D7299: xor ebx, ebx
        ".byte 0x33,0xdb\n\t"
        // 0x005D729B: cmp ecx, ebx
        ".byte 0x3b,0xcb\n\t"
        // 0x005D729D: jne 0x5d72a3
        ".byte 0x75\n\t"
        ".byte .Lreserve_5d7260_5d72a3 - . - 1\n\t"
        // 0x005D729F: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x005D72A1: jmp 0x5d72ab
        ".byte 0xeb\n\t"
        ".byte .Lreserve_5d7260_5d72ab - . - 1\n\t"
        ".Lreserve_5d7260_5d72a3: \n\t"
        // 0x005D72A3: mov eax, dword ptr [esi + 0xc]
        ".byte 0x8b,0x46,0x0c\n\t"
        // 0x005D72A6: sub eax, ecx
        ".byte 0x2b,0xc1\n\t"
        // 0x005D72A8: sar eax, 3
        ".byte 0xc1,0xf8,0x03\n\t"
        ".Lreserve_5d7260_5d72ab: \n\t"
        // 0x005D72AB: cmp eax, edx
        ".byte 0x3b,0xc2\n\t"
        // 0x005D72AD: jae 0x5d7323
        ".byte 0x73\n\t"
        ".byte .Lreserve_5d7260_5d7323 - . - 1\n\t"
        // 0x005D72AF: lea eax, [edx*8]
        ".byte 0x8d,0x04,0xd5,0x00,0x00,0x00,0x00\n\t"
        // 0x005D72B6: push 0x890f10
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(stlPoolTag, +0x0, 0x00890f10) "\n\t"
        // 0x005D72BB: push eax
        ".byte 0x50\n\t"
        // 0x005D72BC: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x005D72C1: mov dword ptr [ebp - 0x14], eax
        ".byte 0x89,0x45,0xec\n\t"
        // 0x005D72C4: call 0x5d29d0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6105552) " - . - 4\n\t"
        // 0x005D72C9: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x005D72CC: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x005D72CF: push edx
        ".byte 0x52\n\t"
        // 0x005D72D0: mov edi, eax
        ".byte 0x8b,0xf8\n\t"
        // 0x005D72D2: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x005D72D5: push esi
        ".byte 0x56\n\t"
        // 0x005D72D6: push edi
        ".byte 0x57\n\t"
        // 0x005D72D7: push eax
        ".byte 0x50\n\t"
        // 0x005D72D8: push ecx
        ".byte 0x51\n\t"
        // 0x005D72D9: mov dword ptr [ebp - 0x18], edi
        ".byte 0x89,0x7d,0xe8\n\t"
        // 0x005D72DC: mov dword ptr [ebp - 4], ebx
        ".byte 0x89,0x5d,0xfc\n\t"
        // 0x005D72DF: call 0x5d17a0
        ".byte 0xe8\n\t"
        ".long %c[pairCopyForward] - . - 4\n\t"
        // 0x005D72E4: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x005D72E7: add esp, 0x14
        ".byte 0x83,0xc4,0x14\n\t"
        // 0x005D72EA: cmp eax, ebx
        ".byte 0x3b,0xc3\n\t"
        // 0x005D72EC: mov dword ptr [ebp - 4], 0xffffffff
        ".byte 0xc7,0x45,0xfc,0xff,0xff,0xff,0xff\n\t"
        // 0x005D72F3: je 0x5d72fd
        ".byte 0x74\n\t"
        ".byte .Lreserve_5d7260_5d72fd - . - 1\n\t"
        // 0x005D72F5: mov ebx, dword ptr [esi + 8]
        ".byte 0x8b,0x5e,0x08\n\t"
        // 0x005D72F8: sub ebx, eax
        ".byte 0x2b,0xd8\n\t"
        // 0x005D72FA: sar ebx, 3
        ".byte 0xc1,0xfb,0x03\n\t"
        ".Lreserve_5d7260_5d72fd: \n\t"
        // 0x005D72FD: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x005D72FF: je 0x5d7312
        ".byte 0x74\n\t"
        ".byte .Lreserve_5d7260_5d7312 - . - 1\n\t"
        // 0x005D7301: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x005D7304: sub ecx, eax
        ".byte 0x2b,0xc8\n\t"
        // 0x005D7306: sar ecx, 3
        ".byte 0xc1,0xf9,0x03\n\t"
        // 0x005D7309: push ecx
        ".byte 0x51\n\t"
        // 0x005D730A: push eax
        ".byte 0x50\n\t"
        // 0x005D730B: mov ecx, esi
        ".byte 0x8b,0xce\n\t"
        // 0x005D730D: call 0x5d1200
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6099456) " - . - 4\n\t"
        ".Lreserve_5d7260_5d7312: \n\t"
        // 0x005D7312: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x005D7315: add edx, edi
        ".byte 0x03,0xd7\n\t"
        // 0x005D7317: lea eax, [edi + ebx*8]
        ".byte 0x8d,0x04,0xdf\n\t"
        // 0x005D731A: mov dword ptr [esi + 0xc], edx
        ".byte 0x89,0x56,0x0c\n\t"
        // 0x005D731D: mov dword ptr [esi + 8], eax
        ".byte 0x89,0x46,0x08\n\t"
        // 0x005D7320: mov dword ptr [esi + 4], edi
        ".byte 0x89,0x7e,0x04\n\t"
        ".Lreserve_5d7260_5d7323: \n\t"
        // 0x005D7323: mov ecx, dword ptr [ebp - 0xc]
        ".byte 0x8b,0x4d,0xf4\n\t"
        // 0x005D7326: pop edi
        ".byte 0x5f\n\t"
        // 0x005D7327: pop esi
        ".byte 0x5e\n\t"
        // 0x005D7328: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x005D732F: pop ebx
        ".byte 0x5b\n\t"
        // 0x005D7330: mov esp, ebp
        ".byte 0x8b,0xe5\n\t"
        // 0x005D7332: pop ebp
        ".byte 0x5d\n\t"
        // 0x005D7333: ret 4
        ".byte 0xc2,0x04,0x00\n\t"
        NFS_ASM_ENTRY(6124342)
        // 0x005D7336: mov ecx, dword ptr [ebp + 8]
        ".byte 0x8b,0x4d,0x08\n\t"
        // 0x005D7339: mov edx, dword ptr [ebp - 0x18]
        ".byte 0x8b,0x55,0xe8\n\t"
        // 0x005D733C: push ecx
        ".byte 0x51\n\t"
        // 0x005D733D: mov ecx, dword ptr [ebp - 0x1c]
        ".byte 0x8b,0x4d,0xe4\n\t"
        // 0x005D7340: push edx
        ".byte 0x52\n\t"
        // 0x005D7341: call 0x5d1200
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6099456) " - . - 4\n\t"
        // 0x005D7346: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x005D7348: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x005D734A: call 0x7c56b0
        ".byte 0xe8\n\t"
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        // 0x005D734F: trap if the exception raiser unexpectedly returns.
        ".byte 0xcc\n\t"
        NFS_ASM_ENTRY(8866448)
        // 0x00874A90: mov eax, 0x8d6f18
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008D6F18, +0x0, 0x008d6f18) "\n\t"
        // 0x00874A95: jmp 0x7c4cd0
        ".byte 0xe9\n\t"
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        : [pairCopyForward] "i" (&::nfs::containers::PairRange::CopyForward)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
void NFS_THISCALL Reserve_5d7360([[maybe_unused]] void* vector,
                                [[maybe_unused]] unsigned count) {
    // Keep the native state-0 fresh-buffer catch, saved formals and publications.
    // Lower allocation/copy/free providers retain their existing defenses.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x005D7360: push ebp
        ".byte 0x55\n\t"
        // 0x005D7361: mov ebp, esp
        ".byte 0x8b,0xec\n\t"
        // 0x005D7363: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x005D7365: push 0x874aa0
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8866464) "\n\t"
        // 0x005D736A: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x005D7370: push eax
        ".byte 0x50\n\t"
        // 0x005D7371: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x005D7378: sub esp, 0x10
        ".byte 0x83,0xec,0x10\n\t"
        // 0x005D737B: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x005D737E: cmp edx, 0x3fffffff
        ".byte 0x81,0xfa,0xff,0xff,0xff,0x3f\n\t"
        // 0x005D7384: push ebx
        ".byte 0x53\n\t"
        // 0x005D7385: push esi
        ".byte 0x56\n\t"
        // 0x005D7386: push edi
        ".byte 0x57\n\t"
        // 0x005D7387: mov esi, ecx
        ".byte 0x8b,0xf1\n\t"
        // 0x005D7389: mov dword ptr [ebp - 0x10], esp
        ".byte 0x89,0x65,0xf0\n\t"
        // 0x005D738C: mov dword ptr [ebp - 0x1c], esi
        ".byte 0x89,0x75,0xe4\n\t"
        // 0x005D738F: jbe 0x5d7396
        ".byte 0x76\n\t"
        ".byte .Lreserve_5d7360_5d7396 - . - 1\n\t"
        // 0x005D7391: call 0x5d6670
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6121072) " - . - 4\n\t"
        ".Lreserve_5d7360_5d7396: \n\t"
        // 0x005D7396: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x005D7399: xor ebx, ebx
        ".byte 0x33,0xdb\n\t"
        // 0x005D739B: cmp ecx, ebx
        ".byte 0x3b,0xcb\n\t"
        // 0x005D739D: jne 0x5d73a3
        ".byte 0x75\n\t"
        ".byte .Lreserve_5d7360_5d73a3 - . - 1\n\t"
        // 0x005D739F: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x005D73A1: jmp 0x5d73ab
        ".byte 0xeb\n\t"
        ".byte .Lreserve_5d7360_5d73ab - . - 1\n\t"
        ".Lreserve_5d7360_5d73a3: \n\t"
        // 0x005D73A3: mov eax, dword ptr [esi + 0xc]
        ".byte 0x8b,0x46,0x0c\n\t"
        // 0x005D73A6: sub eax, ecx
        ".byte 0x2b,0xc1\n\t"
        // 0x005D73A8: sar eax, 2
        ".byte 0xc1,0xf8,0x02\n\t"
        ".Lreserve_5d7360_5d73ab: \n\t"
        // 0x005D73AB: cmp eax, edx
        ".byte 0x3b,0xc2\n\t"
        // 0x005D73AD: jae 0x5d743c
        ".byte 0x0f,0x83\n\t"
        ".long .Lreserve_5d7360_5d743c - . - 4\n\t"
        // 0x005D73B3: lea eax, [edx*4]
        ".byte 0x8d,0x04,0x95,0x00,0x00,0x00,0x00\n\t"
        // 0x005D73BA: push 0x890f10
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(stlPoolTag, +0x0, 0x00890f10) "\n\t"
        // 0x005D73BF: push eax
        ".byte 0x50\n\t"
        // 0x005D73C0: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x005D73C5: mov dword ptr [ebp - 0x14], eax
        ".byte 0x89,0x45,0xec\n\t"
        // 0x005D73C8: call 0x5d29d0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6105552) " - . - 4\n\t"
        // 0x005D73CD: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x005D73D0: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x005D73D3: push edx
        ".byte 0x52\n\t"
        // 0x005D73D4: mov edi, eax
        ".byte 0x8b,0xf8\n\t"
        // 0x005D73D6: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x005D73D9: push esi
        ".byte 0x56\n\t"
        // 0x005D73DA: push edi
        ".byte 0x57\n\t"
        // 0x005D73DB: push eax
        ".byte 0x50\n\t"
        // 0x005D73DC: push ecx
        ".byte 0x51\n\t"
        // 0x005D73DD: mov dword ptr [ebp - 0x18], edi
        ".byte 0x89,0x7d,0xe8\n\t"
        // 0x005D73E0: mov dword ptr [ebp - 4], ebx
        ".byte 0x89,0x5d,0xfc\n\t"
        // 0x005D73E3: call 0x5d4e80
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6114944) " - . - 4\n\t"
        // 0x005D73E8: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x005D73EB: add esp, 0x14
        ".byte 0x83,0xc4,0x14\n\t"
        // 0x005D73EE: cmp eax, ebx
        ".byte 0x3b,0xc3\n\t"
        // 0x005D73F0: mov dword ptr [ebp - 4], 0xffffffff
        ".byte 0xc7,0x45,0xfc,0xff,0xff,0xff,0xff\n\t"
        // 0x005D73F7: je 0x5d7401
        ".byte 0x74\n\t"
        ".byte .Lreserve_5d7360_5d7401 - . - 1\n\t"
        // 0x005D73F9: mov ebx, dword ptr [esi + 8]
        ".byte 0x8b,0x5e,0x08\n\t"
        // 0x005D73FC: sub ebx, eax
        ".byte 0x2b,0xd8\n\t"
        // 0x005D73FE: sar ebx, 2
        ".byte 0xc1,0xfb,0x02\n\t"
        ".Lreserve_5d7360_5d7401: \n\t"
        // 0x005D7401: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x005D7403: je 0x5d742b
        ".byte 0x74\n\t"
        ".byte .Lreserve_5d7360_5d742b - . - 1\n\t"
        // 0x005D7405: mov ecx, dword ptr [ebp + 8]
        ".byte 0x8b,0x4d,0x08\n\t"
        // 0x005D7408: mov edx, dword ptr [esi + 8]
        ".byte 0x8b,0x56,0x08\n\t"
        // 0x005D740B: push ecx
        ".byte 0x51\n\t"
        // 0x005D740C: push esi
        ".byte 0x56\n\t"
        // 0x005D740D: push edx
        ".byte 0x52\n\t"
        // 0x005D740E: push eax
        ".byte 0x50\n\t"
        // 0x005D740F: call 0x5d5470
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6116464) " - . - 4\n\t"
        // 0x005D7414: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // Retained Count null-first guard after Destroy; avoid reading end on NULL.
        ".byte 0x85,0xc0\n\t"
        ".byte 0x74\n\t"
        ".byte .Lreserve_5d7360_null_room - . - 1\n\t"
        // 0x005D7417: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x005D741A: sub ecx, eax
        ".byte 0x2b,0xc8\n\t"
        // 0x005D741C: add esp, 0x10
        ".byte 0x83,0xc4,0x10\n\t"
        // 0x005D741F: sar ecx, 2
        ".byte 0xc1,0xf9,0x02\n\t"
        // Keep the post-destroy NULL branch balanced after the four-word call.
        ".byte 0xeb\n\t"
        ".byte .Lreserve_5d7360_room_ready - . - 1\n\t"
        ".Lreserve_5d7360_null_room: \n\t"
        ".byte 0x33,0xc9\n\t"
        ".byte 0x83,0xc4,0x10\n\t"
        ".Lreserve_5d7360_room_ready: \n\t"
        // 0x005D7422: push ecx
        ".byte 0x51\n\t"
        // 0x005D7423: push eax
        ".byte 0x50\n\t"
        // 0x005D7424: mov ecx, esi
        ".byte 0x8b,0xce\n\t"
        // 0x005D7426: call 0x5d1290
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6099600) " - . - 4\n\t"
        ".Lreserve_5d7360_5d742b: \n\t"
        // 0x005D742B: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x005D742E: add edx, edi
        ".byte 0x03,0xd7\n\t"
        // 0x005D7430: lea eax, [edi + ebx*4]
        ".byte 0x8d,0x04,0x9f\n\t"
        // 0x005D7433: mov dword ptr [esi + 0xc], edx
        ".byte 0x89,0x56,0x0c\n\t"
        // 0x005D7436: mov dword ptr [esi + 8], eax
        ".byte 0x89,0x46,0x08\n\t"
        // 0x005D7439: mov dword ptr [esi + 4], edi
        ".byte 0x89,0x7e,0x04\n\t"
        ".Lreserve_5d7360_5d743c: \n\t"
        // 0x005D743C: mov ecx, dword ptr [ebp - 0xc]
        ".byte 0x8b,0x4d,0xf4\n\t"
        // 0x005D743F: pop edi
        ".byte 0x5f\n\t"
        // 0x005D7440: pop esi
        ".byte 0x5e\n\t"
        // 0x005D7441: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x005D7448: pop ebx
        ".byte 0x5b\n\t"
        // 0x005D7449: mov esp, ebp
        ".byte 0x8b,0xe5\n\t"
        // 0x005D744B: pop ebp
        ".byte 0x5d\n\t"
        // 0x005D744C: ret 4
        ".byte 0xc2,0x04,0x00\n\t"
        NFS_ASM_ENTRY(6124623)
        // 0x005D744F: mov ecx, dword ptr [ebp + 8]
        ".byte 0x8b,0x4d,0x08\n\t"
        // 0x005D7452: mov edx, dword ptr [ebp - 0x18]
        ".byte 0x8b,0x55,0xe8\n\t"
        // 0x005D7455: push ecx
        ".byte 0x51\n\t"
        // 0x005D7456: mov ecx, dword ptr [ebp - 0x1c]
        ".byte 0x8b,0x4d,0xe4\n\t"
        // 0x005D7459: push edx
        ".byte 0x52\n\t"
        // 0x005D745A: call 0x5d1290
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6099600) " - . - 4\n\t"
        // 0x005D745F: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x005D7461: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x005D7463: call 0x7c56b0
        ".byte 0xe8\n\t"
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        // 0x005D7468: trap if the exception raiser unexpectedly returns.
        ".byte 0xcc\n\t"
        NFS_ASM_ENTRY(8866464)
        // 0x00874AA0: mov eax, 0x8d6f68
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008D6F68, +0x0, 0x008d6f68) "\n\t"
        // 0x00874AA5: jmp 0x7c4cd0
        ".byte 0xe9\n\t"
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
void NFS_THISCALL Reserve_662ce0(void* vector, unsigned count) {
    static_cast<message::ObserverList*>(vector)->Reserve(count);
}
void NFS_THISCALL Reserve_6e3ac0([[maybe_unused]] void* vector,
                                [[maybe_unused]] unsigned count) {
    // Keep the native state-0 fresh-buffer catch, saved formals and publications.
    // Lower allocation/copy/free providers retain their existing defenses.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006E3AC0: push ebp
        ".byte 0x55\n\t"
        // 0x006E3AC1: mov ebp, esp
        ".byte 0x8b,0xec\n\t"
        // 0x006E3AC3: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006E3AC5: push 0x87e6a0
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8906400) "\n\t"
        // 0x006E3ACA: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006E3AD0: push eax
        ".byte 0x50\n\t"
        // 0x006E3AD1: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006E3AD8: sub esp, 0x10
        ".byte 0x83,0xec,0x10\n\t"
        // 0x006E3ADB: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x006E3ADE: cmp edx, 0x1fffffff
        ".byte 0x81,0xfa,0xff,0xff,0xff,0x1f\n\t"
        // 0x006E3AE4: push ebx
        ".byte 0x53\n\t"
        // 0x006E3AE5: push esi
        ".byte 0x56\n\t"
        // 0x006E3AE6: push edi
        ".byte 0x57\n\t"
        // 0x006E3AE7: mov esi, ecx
        ".byte 0x8b,0xf1\n\t"
        // 0x006E3AE9: mov dword ptr [ebp - 0x10], esp
        ".byte 0x89,0x65,0xf0\n\t"
        // 0x006E3AEC: mov dword ptr [ebp - 0x1c], esi
        ".byte 0x89,0x75,0xe4\n\t"
        // 0x006E3AEF: jbe 0x6e3af6
        ".byte 0x76\n\t"
        ".byte .Lreserve_6e3ac0_6e3af6 - . - 1\n\t"
        // 0x006E3AF1: call 0x6e3200
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(7221760) " - . - 4\n\t"
        ".Lreserve_6e3ac0_6e3af6: \n\t"
        // 0x006E3AF6: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x006E3AF9: xor ebx, ebx
        ".byte 0x33,0xdb\n\t"
        // 0x006E3AFB: cmp ecx, ebx
        ".byte 0x3b,0xcb\n\t"
        // 0x006E3AFD: jne 0x6e3b03
        ".byte 0x75\n\t"
        ".byte .Lreserve_6e3ac0_6e3b03 - . - 1\n\t"
        // 0x006E3AFF: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x006E3B01: jmp 0x6e3b0b
        ".byte 0xeb\n\t"
        ".byte .Lreserve_6e3ac0_6e3b0b - . - 1\n\t"
        ".Lreserve_6e3ac0_6e3b03: \n\t"
        // 0x006E3B03: mov eax, dword ptr [esi + 0xc]
        ".byte 0x8b,0x46,0x0c\n\t"
        // 0x006E3B06: sub eax, ecx
        ".byte 0x2b,0xc1\n\t"
        // 0x006E3B08: sar eax, 3
        ".byte 0xc1,0xf8,0x03\n\t"
        ".Lreserve_6e3ac0_6e3b0b: \n\t"
        // 0x006E3B0B: cmp eax, edx
        ".byte 0x3b,0xc2\n\t"
        // 0x006E3B0D: jae 0x6e3b8e
        ".byte 0x73\n\t"
        ".byte .Lreserve_6e3ac0_6e3b8e - . - 1\n\t"
        // 0x006E3B0F: lea eax, [edx*8]
        ".byte 0x8d,0x04,0xd5,0x00,0x00,0x00,0x00\n\t"
        // 0x006E3B16: push 0x890f10
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(stlPoolTag, +0x0, 0x00890f10) "\n\t"
        // 0x006E3B1B: push eax
        ".byte 0x50\n\t"
        // 0x006E3B1C: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006E3B21: mov dword ptr [ebp - 0x14], eax
        ".byte 0x89,0x45,0xec\n\t"
        // 0x006E3B24: call 0x5d29d0
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6105552) " - . - 4\n\t"
        // 0x006E3B29: mov edx, dword ptr [ebp + 8]
        ".byte 0x8b,0x55,0x08\n\t"
        // 0x006E3B2C: mov ecx, dword ptr [esi + 4]
        ".byte 0x8b,0x4e,0x04\n\t"
        // 0x006E3B2F: push edx
        ".byte 0x52\n\t"
        // 0x006E3B30: mov edi, eax
        ".byte 0x8b,0xf8\n\t"
        // 0x006E3B32: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x006E3B35: push esi
        ".byte 0x56\n\t"
        // 0x006E3B36: push edi
        ".byte 0x57\n\t"
        // 0x006E3B37: push eax
        ".byte 0x50\n\t"
        // 0x006E3B38: push ecx
        ".byte 0x51\n\t"
        // 0x006E3B39: mov dword ptr [ebp - 0x18], edi
        ".byte 0x89,0x7d,0xe8\n\t"
        // 0x006E3B3C: mov dword ptr [ebp - 4], ebx
        ".byte 0x89,0x5d,0xfc\n\t"
        // 0x006E3B3F: call 0x6ddaa0
        ".byte 0xe8\n\t"
        ".long %c[pairCopyForward] - . - 4\n\t"
        // 0x006E3B44: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x006E3B47: add esp, 0x14
        ".byte 0x83,0xc4,0x14\n\t"
        // 0x006E3B4A: cmp eax, ebx
        ".byte 0x3b,0xc3\n\t"
        // 0x006E3B4C: mov dword ptr [ebp - 4], 0xffffffff
        ".byte 0xc7,0x45,0xfc,0xff,0xff,0xff,0xff\n\t"
        // 0x006E3B53: je 0x6e3b5d
        ".byte 0x74\n\t"
        ".byte .Lreserve_6e3ac0_6e3b5d - . - 1\n\t"
        // 0x006E3B55: mov ebx, dword ptr [esi + 8]
        ".byte 0x8b,0x5e,0x08\n\t"
        // 0x006E3B58: sub ebx, eax
        ".byte 0x2b,0xd8\n\t"
        // 0x006E3B5A: sar ebx, 3
        ".byte 0xc1,0xfb,0x03\n\t"
        ".Lreserve_6e3ac0_6e3b5d: \n\t"
        // 0x006E3B5D: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x006E3B5F: je 0x6e3b7d
        ".byte 0x74\n\t"
        ".byte .Lreserve_6e3ac0_6e3b7d - . - 1\n\t"
        // 0x006E3B61: mov ecx, dword ptr [esi + 0xc]
        ".byte 0x8b,0x4e,0x0c\n\t"
        // 0x006E3B64: sub ecx, eax
        ".byte 0x2b,0xc8\n\t"
        // 0x006E3B66: sar ecx, 3
        ".byte 0xc1,0xf9,0x03\n\t"
        // 0x006E3B69: push 0x890f10
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(stlPoolTag, +0x0, 0x00890f10) "\n\t"
        // 0x006E3B6E: shl ecx, 3
        ".byte 0xc1,0xe1,0x03\n\t"
        // 0x006E3B71: push ecx
        ".byte 0x51\n\t"
        // 0x006E3B72: push eax
        ".byte 0x50\n\t"
        // 0x006E3B73: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x006E3B78: call 0x5d0370
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(6095728) " - . - 4\n\t"
        ".Lreserve_6e3ac0_6e3b7d: \n\t"
        // 0x006E3B7D: mov edx, dword ptr [ebp - 0x14]
        ".byte 0x8b,0x55,0xec\n\t"
        // 0x006E3B80: add edx, edi
        ".byte 0x03,0xd7\n\t"
        // 0x006E3B82: lea eax, [edi + ebx*8]
        ".byte 0x8d,0x04,0xdf\n\t"
        // 0x006E3B85: mov dword ptr [esi + 0xc], edx
        ".byte 0x89,0x56,0x0c\n\t"
        // 0x006E3B88: mov dword ptr [esi + 8], eax
        ".byte 0x89,0x46,0x08\n\t"
        // 0x006E3B8B: mov dword ptr [esi + 4], edi
        ".byte 0x89,0x7e,0x04\n\t"
        ".Lreserve_6e3ac0_6e3b8e: \n\t"
        // 0x006E3B8E: mov ecx, dword ptr [ebp - 0xc]
        ".byte 0x8b,0x4d,0xf4\n\t"
        // 0x006E3B91: pop edi
        ".byte 0x5f\n\t"
        // 0x006E3B92: pop esi
        ".byte 0x5e\n\t"
        // 0x006E3B93: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006E3B9A: pop ebx
        ".byte 0x5b\n\t"
        // 0x006E3B9B: mov esp, ebp
        ".byte 0x8b,0xe5\n\t"
        // 0x006E3B9D: pop ebp
        ".byte 0x5d\n\t"
        // 0x006E3B9E: ret 4
        ".byte 0xc2,0x04,0x00\n\t"
        NFS_ASM_ENTRY(7224225)
        // 0x006E3BA1: mov ecx, dword ptr [ebp + 8]
        ".byte 0x8b,0x4d,0x08\n\t"
        // 0x006E3BA4: mov edx, dword ptr [ebp - 0x18]
        ".byte 0x8b,0x55,0xe8\n\t"
        // 0x006E3BA7: push ecx
        ".byte 0x51\n\t"
        // 0x006E3BA8: mov ecx, dword ptr [ebp - 0x1c]
        ".byte 0x8b,0x4d,0xe4\n\t"
        // 0x006E3BAB: push edx
        ".byte 0x52\n\t"
        // 0x006E3BAC: call 0x6cc340
        ".byte 0xe8\n\t"
        ".long " NFS_ASM_CODE(7127872) " - . - 4\n\t"
        // 0x006E3BB1: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006E3BB3: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x006E3BB5: call 0x7c56b0
        ".byte 0xe8\n\t"
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        // 0x006E3BBA: trap if the exception raiser unexpectedly returns.
        ".byte 0xcc\n\t"
        NFS_ASM_ENTRY(8906400)
        // 0x0087E6A0: mov eax, 0x8e1b0c
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008E1B0C, +0x0, 0x008e1b0c) "\n\t"
        // 0x0087E6A5: jmp 0x7c4cd0
        ".byte 0xe9\n\t"
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        : [pairCopyForward] "i" (&::nfs::containers::PairRange::CopyForward)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00438810, nfs::stl::Reserve_438810);
NFS_DIAGNOSTIC_CODE(0x00438810, nfs::stl::Reserve_438810);
NFS_BIND_CODE(0x00438b20, nfs::stl::Reserve_438b20);
NFS_DIAGNOSTIC_CODE(0x00438b20, nfs::stl::Reserve_438b20);
NFS_BIND_CODE(0x00438c60, nfs::stl::Reserve_438c60);
NFS_DIAGNOSTIC_CODE(0x00438c60, nfs::stl::Reserve_438c60);
NFS_BIND_CODE(0x00438fa0, nfs::stl::Reserve_438fa0);
NFS_DIAGNOSTIC_CODE(0x00438fa0, nfs::stl::Reserve_438fa0);
NFS_BIND_CODE(0x005ab070, nfs::stl::Reserve_5ab070);
NFS_DIAGNOSTIC_CODE(0x005ab070, nfs::stl::Reserve_5ab070);
NFS_BIND_CODE(0x005d7260, nfs::stl::Reserve_5d7260);
NFS_DIAGNOSTIC_CODE(0x005d7260, nfs::stl::Reserve_5d7260);
NFS_BIND_CODE(0x005d7360, nfs::stl::Reserve_5d7360);
NFS_DIAGNOSTIC_CODE(0x005d7360, nfs::stl::Reserve_5d7360);
NFS_BIND_CODE(0x00662ce0, nfs::stl::Reserve_662ce0);
NFS_DIAGNOSTIC_CODE(0x00662ce0, nfs::stl::Reserve_662ce0);
NFS_BIND_CODE(0x006e3ac0, nfs::stl::Reserve_6e3ac0);
NFS_DIAGNOSTIC_CODE(0x006e3ac0, nfs::stl::Reserve_6e3ac0);
