#include "core/hook.h"
#include "core/original.h"

// Table entries of the zPhysics classes that reach a state block through a
// handle: the word at +0x28 (or +0x30) points at a word that points at the
// block. They read or set the flag byte at +0x1C, the mode bytes at
// +0x5C..+0x5E, and hand out parts of the block. Where the original sets
// only al, the rest of eax is what the handle word left there, and so it is
// here.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The handle at `offset`: the word there and the block it points at.
void* Handle(void* self, unsigned offset) {
    return At<void*>(self, offset);
}

unsigned char* Block(void* self, unsigned offset) {
    return *static_cast<unsigned char**>(Handle(self, offset));
}



}  // namespace

// 0x00670F40, 17 bytes. 1 when the byte at +0x5D of the block (+0x28) is
// not 2, else 0; whole eax. Thiscall, `ret`.
__attribute__((naked)) int NFS_THISCALL ModeNotTwo_670f40([[maybe_unused]] void* self) {
    // The original returns the block in ECX and replaces DL with the mode byte.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov dl, byte ptr [ecx + 0x5d]\n\t"
        ".byte 0x33,0xc0 # xor eax,eax: preserve original encoding\n\t"
        "cmp dl, 2\n\t"
        "setne al\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00670F60, 17 bytes. 1 when that byte is 1, else 0; whole eax.
// Thiscall, `ret`.
__attribute__((naked)) int NFS_THISCALL ModeIsOne_670f60([[maybe_unused]] void* self) {
    // The original returns the block in ECX and replaces DL with the mode byte.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov dl, byte ptr [ecx + 0x5d]\n\t"
        ".byte 0x33,0xc0 # xor eax,eax: preserve original encoding\n\t"
        "cmp dl, 1\n\t"
        "sete al\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00670FA0, 13 bytes. al = bits 2..3 of the flag byte (+0x1C) not both
// clear (`test BYTE PTR [ecx+0x1c],0xc; setne al`). Thiscall, `ret`.
__attribute__((naked)) unsigned NFS_THISCALL AnyFlags_670fa0([[maybe_unused]] void* self) {
    // ECX/EDX and defined EFLAGS follow the original physical entry, including partial AL writes.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "test byte ptr [ecx + 0x1c], 0xc\n\t"
        "setne al\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00670FB0, 14 bytes. al = bit 2 of the flag byte. Thiscall, `ret`.
__attribute__((naked)) unsigned NFS_THISCALL Flag2_670fb0([[maybe_unused]] void* self) {
    // ECX/EDX and defined EFLAGS follow the original physical entry, including partial AL writes.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov al, byte ptr [ecx + 0x1c]\n\t"
        "shr al, 2\n\t"
        "and al, 1\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00670FC0, 14 bytes. al = bit 3 of the flag byte. Thiscall, `ret`.
__attribute__((naked)) unsigned NFS_THISCALL Flag3_670fc0([[maybe_unused]] void* self) {
    // ECX/EDX and defined EFLAGS follow the original physical entry, including partial AL writes.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov al, byte ptr [ecx + 0x1c]\n\t"
        "shr al, 3\n\t"
        "and al, 1\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00670FD0, 13 bytes. al = bit 1 of the flag byte. Thiscall, `ret`.
__attribute__((naked)) unsigned NFS_THISCALL Flag1_670fd0([[maybe_unused]] void* self) {
    // ECX/EDX and defined EFLAGS follow the original physical entry, including partial AL writes.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov al, byte ptr [ecx + 0x1c]\n\t"
        "shr al, 1\n\t"
        "and al, 1\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00670FE0, 14 bytes. al = bit 7 of the flag byte. Thiscall, `ret`.
__attribute__((naked)) unsigned NFS_THISCALL Flag7_670fe0([[maybe_unused]] void* self) {
    // ECX/EDX and defined EFLAGS follow the original physical entry, including partial AL writes.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov al, byte ptr [ecx + 0x1c]\n\t"
        "shr al, 7\n\t"
        "and al, 1\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00671020, 14 bytes. al = the byte at +0x5C is not zero. Thiscall,
// `ret`.
__attribute__((naked)) unsigned NFS_THISCALL HasKind_671020([[maybe_unused]] void* self) {
    // ECX/EDX and defined EFLAGS follow the original physical entry, including partial AL writes.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov al, byte ptr [ecx + 0x5c]\n\t"
        "test al, al\n\t"
        "setne al\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00671030, 10 bytes. The byte at +0x5C sign-extended (`movsx`).
// Thiscall, `ret`.
__attribute__((naked)) int NFS_THISCALL Kind_671030([[maybe_unused]] void* self) {
    // The original returns the block pointer in ECX as an additional physical output.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "movsx eax, byte ptr [ecx + 0x5c]\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00671140, 10 bytes. The byte at +0x5E of the block behind +0x30,
// zero-extended. Thiscall, `ret`.
__attribute__((naked)) int NFS_THISCALL Byte5e_671140([[maybe_unused]] void* self) {
    // The original returns the block pointer in ECX as an additional physical output.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x30]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "movzx eax, byte ptr [ecx + 0x5e]\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00671160, 9 bytes. The float at +0x2C of the block behind +0x30, left
// in st(0). Thiscall, `ret`.
__attribute__((naked)) float NFS_THISCALL Value2c_671160([[maybe_unused]] void* self) {
    // Preserve EAX=handle, ECX=block and the original single FLD DWORD x87 operation.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x30]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "fld dword ptr [ecx + 0x2c]\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00671180, 9 bytes. The address +0x10 in the block behind +0x30.
// Thiscall, `ret`.
void* NFS_THISCALL Part10_671180(void* self) {
    return Block(self, 0x30) + 0x10;
}

// 0x00671190, 9 bytes. The address +0x20 in that block. Thiscall, `ret`.
void* NFS_THISCALL Part20_671190(void* self) {
    return Block(self, 0x30) + 0x20;
}

// 0x006711A0, 9 bytes. The address +0x30 in that block. Thiscall, `ret`.
void* NFS_THISCALL Part30_6711a0(void* self) {
    return Block(self, 0x30) + 0x30;
}

// 0x00697010, 15 bytes. Stores the stack word at +0x6C of the block behind
// +0x30. Thiscall, `ret 0x4`.
__attribute__((naked)) void NFS_THISCALL Set6c_697010([[maybe_unused]] void* self, [[maybe_unused]] unsigned value) {
    // Preserve handle dereference before the stack argument read, EAX=handle and ECX=block.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x30]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov edx, dword ptr [esp + 4]\n\t"
        "mov dword ptr [ecx + 0x6c], edx\n\t"
        "ret 4\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00697250, 10 bytes. Sets bit 0 of the flag byte (+0x1C of the block
// behind +0x28). Thiscall, `ret`.
void NFS_THISCALL SetFlag0_697250(void* self) {
    Block(self, 0x28)[0x1c] |= 0x1;
}

// 0x00697260, 16 bytes. 1 when bit 0 of the flag byte is clear, else 0;
// whole eax (`xor eax,eax; mov al,..; not al; and eax,1`). Thiscall, `ret`.
__attribute__((naked)) int NFS_THISCALL Flag0Clear_697260([[maybe_unused]] void* self) {
    // The original returns the block pointer in ECX as an additional physical output.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        ".byte 0x33,0xc0 # xor eax,eax: preserve original encoding\n\t"
        "mov al, byte ptr [ecx + 0x1c]\n\t"
        "not al\n\t"
        "and eax, 1\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00697270, 10 bytes. Clears bit 0 of the flag byte. Thiscall, `ret`.
void NFS_THISCALL ClearFlag0_697270(void* self) {
    Block(self, 0x28)[0x1c] &= 0xfe;
}

// 0x00697280, 10 bytes. Sets the byte at +0x5D of the block to 2.
// Thiscall, `ret`.
__attribute__((naked)) void NFS_THISCALL SetModeTwo_697280([[maybe_unused]] void* self) {
    // Preserve EAX=handle and ECX=block while storing the mode byte.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0x28]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov byte ptr [ecx + 0x5d], 2\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}


void* NFS_THISCALL StatePart10FromFace08(void* face) {
    return Part10_671180(static_cast<char*>(face) - 0x08);
}

void* NFS_THISCALL StatePart20FromFace08(void* face) {
    return Part20_671190(static_cast<char*>(face) - 0x08);
}

void* NFS_THISCALL StatePart30FromFace08(void* face) {
    return Part30_6711a0(static_cast<char*>(face) - 0x08);
}

void* NFS_THISCALL StatePart10FromFace18(void* face) {
    return Part10_671180(static_cast<char*>(face) - 0x18);
}

void* NFS_THISCALL StatePart30FromFace18(void* face) {
    return Part30_6711a0(static_cast<char*>(face) - 0x18);
}

void* NFS_THISCALL StatePart20FromFace18(void* face) {
    return Part20_671190(static_cast<char*>(face) - 0x18);
}

void* NFS_THISCALL StateBlockFromFace18(void* face) {
    return Block(static_cast<char*>(face) - 0x18, 0x30);
}

// Keep the single x87 load and the handle/block register results.
__attribute__((naked, noipa)) float NFS_THISCALL StateFloatFromFace18(void*) {
    asm volatile("subl $0x18, %%ecx\n\tjmp %P0"
                 : : "i"(&Value2c_671160) : "memory");
}

void* NFS_THISCALL StateStorageFromFace10(void* face) {
    return static_cast<char*>(face) - 0x10 + 0xa0;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00670f40, nfs::car::ModeNotTwo_670f40);
NFS_DIAGNOSTIC_CODE(0x00670f40, nfs::car::ModeNotTwo_670f40);
NFS_BIND_CODE(0x00670f60, nfs::car::ModeIsOne_670f60);
NFS_DIAGNOSTIC_CODE(0x00670f60, nfs::car::ModeIsOne_670f60);
NFS_BIND_CODE(0x00670fa0, nfs::car::AnyFlags_670fa0);
NFS_DIAGNOSTIC_CODE(0x00670fa0, nfs::car::AnyFlags_670fa0);
NFS_BIND_CODE(0x00670fb0, nfs::car::Flag2_670fb0);
NFS_DIAGNOSTIC_CODE(0x00670fb0, nfs::car::Flag2_670fb0);
NFS_BIND_CODE(0x00670fc0, nfs::car::Flag3_670fc0);
NFS_DIAGNOSTIC_CODE(0x00670fc0, nfs::car::Flag3_670fc0);
NFS_BIND_CODE(0x00670fd0, nfs::car::Flag1_670fd0);
NFS_DIAGNOSTIC_CODE(0x00670fd0, nfs::car::Flag1_670fd0);
NFS_BIND_CODE(0x00670fe0, nfs::car::Flag7_670fe0);
NFS_DIAGNOSTIC_CODE(0x00670fe0, nfs::car::Flag7_670fe0);
NFS_BIND_CODE(0x00671020, nfs::car::HasKind_671020);
NFS_DIAGNOSTIC_CODE(0x00671020, nfs::car::HasKind_671020);
NFS_BIND_CODE(0x00671030, nfs::car::Kind_671030);
NFS_DIAGNOSTIC_CODE(0x00671030, nfs::car::Kind_671030);
NFS_BIND_CODE(0x00671140, nfs::car::Byte5e_671140);
NFS_DIAGNOSTIC_CODE(0x00671140, nfs::car::Byte5e_671140);
NFS_BIND_CODE(0x00671160, nfs::car::Value2c_671160);
NFS_DIAGNOSTIC_CODE(0x00671160, nfs::car::Value2c_671160);
NFS_BIND_CODE(0x00671180, nfs::car::Part10_671180);
NFS_DIAGNOSTIC_CODE(0x00671180, nfs::car::Part10_671180);
NFS_BIND_CODE(0x00671190, nfs::car::Part20_671190);
NFS_DIAGNOSTIC_CODE(0x00671190, nfs::car::Part20_671190);
NFS_BIND_CODE(0x006711a0, nfs::car::Part30_6711a0);
NFS_DIAGNOSTIC_CODE(0x006711a0, nfs::car::Part30_6711a0);
NFS_BIND_CODE(0x00697010, nfs::car::Set6c_697010);
NFS_DIAGNOSTIC_CODE(0x00697010, nfs::car::Set6c_697010);
NFS_BIND_CODE(0x00697250, nfs::car::SetFlag0_697250);
NFS_DIAGNOSTIC_CODE(0x00697250, nfs::car::SetFlag0_697250);
NFS_BIND_CODE(0x00697260, nfs::car::Flag0Clear_697260);
NFS_DIAGNOSTIC_CODE(0x00697260, nfs::car::Flag0Clear_697260);
NFS_BIND_CODE(0x00697270, nfs::car::ClearFlag0_697270);
NFS_DIAGNOSTIC_CODE(0x00697270, nfs::car::ClearFlag0_697270);
NFS_BIND_CODE(0x00697280, nfs::car::SetModeTwo_697280);
NFS_DIAGNOSTIC_CODE(0x00697280, nfs::car::SetModeTwo_697280);

NFS_BIND_CODE(0x00676da0, nfs::car::StatePart10FromFace08);
NFS_DIAGNOSTIC_CODE(0x00676da0, nfs::car::StatePart10FromFace08);
NFS_BIND_CODE(0x00676db0, nfs::car::StatePart20FromFace08);
NFS_DIAGNOSTIC_CODE(0x00676db0, nfs::car::StatePart20FromFace08);
NFS_BIND_CODE(0x00676dc0, nfs::car::StatePart30FromFace08);
NFS_DIAGNOSTIC_CODE(0x00676dc0, nfs::car::StatePart30FromFace08);
NFS_BIND_CODE(0x00676dd0, nfs::car::StatePart10FromFace18);
NFS_DIAGNOSTIC_CODE(0x00676dd0, nfs::car::StatePart10FromFace18);
NFS_BIND_CODE(0x00676de0, nfs::car::StatePart30FromFace18);
NFS_DIAGNOSTIC_CODE(0x00676de0, nfs::car::StatePart30FromFace18);
NFS_BIND_CODE(0x00676df0, nfs::car::StatePart20FromFace18);
NFS_DIAGNOSTIC_CODE(0x00676df0, nfs::car::StatePart20FromFace18);
NFS_BIND_CODE(0x00676e00, nfs::car::StateBlockFromFace18);
NFS_DIAGNOSTIC_CODE(0x00676e00, nfs::car::StateBlockFromFace18);
NFS_BIND_CODE(0x00676e10, nfs::car::StateFloatFromFace18);
NFS_DIAGNOSTIC_CODE(0x00676e10, nfs::car::StateFloatFromFace18);

NFS_BIND_CODE(0x00670f20, nfs::car::StateStorageFromFace10);
NFS_DIAGNOSTIC_CODE(0x00670f20, nfs::car::StateStorageFromFace10);
