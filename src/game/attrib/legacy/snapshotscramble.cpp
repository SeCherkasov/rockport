#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/native_frame_unwind.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// The native walker branches retain the original FS registration, state
// transitions and true argument scratch words used by their unwind actions.
// The existing ordinary fallback remains for other template parameters.

namespace nfs::attrib {

extern void ReleaseNarrowWalkHeadOnUnwind() __asm__(NFS_ASM_CODE(8865936));
extern void ReleaseNarrowWalkEntryOnUnwind() __asm__(NFS_ASM_CODE(8865953));
extern void ReleaseWideWalkHeadOnUnwind() __asm__(NFS_ASM_CODE(8866048));
extern void ReleaseWideWalkEntryOnUnwind() __asm__(NFS_ASM_CODE(8866068));

namespace {
constexpr platform::NativeCleanupStep kNarrowWalkCleanupSteps[] = {
    {-1, &ReleaseNarrowWalkHeadOnUnwind},
    {-1, &ReleaseNarrowWalkEntryOnUnwind},
};
constexpr platform::NativeCleanupPlan kNarrowWalkCleanupPlan(kNarrowWalkCleanupSteps);

constexpr platform::NativeCleanupStep kWideWalkCleanupSteps[] = {
    {-1, &ReleaseWideWalkHeadOnUnwind},
    {-1, &ReleaseWideWalkEntryOnUnwind},
};
constexpr platform::NativeCleanupPlan kWideWalkCleanupPlan(kWideWalkCleanupSteps);


template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// 0x005D0DF0, the visitor the two walkers hand every entry to. It takes the
// entry in ecx and one more pointer on the stack, and ends on `ret 4`.
using VisitFn = void NFS_THISCALL(void*, void*);

}  // namespace

// 0x005D2F40 and 0x005D3080. One shape with two numbers changed.
//
// The object carries a pointer at +0x0C which is an offset from the object
// itself when bit one of the byte at +0x04 is set, and an address otherwise.
// What it points at is a counted table: a word of count, a word beside it,
// and then the count words themselves, with the entries proper beginning
// after them. Every entry, and the head in front of them, is handed to
// 0x005D0DF0 together with the second argument.
//
// The two differ in three places, which is what the template arguments are:
// where the count sits, how wide an entry is, and what the head is. In
// 0x005D2F40 the count is at +0x04 and the head is the table itself; in
// 0x005D3080 the count is at +0x00, the head is four bytes into the table,
// and entries are eight bytes wide, visited at their second word.
//
// The count is read again on every turn of the loop, so a visitor that
// shortens the table is seen. The base of the entries is not -- it is worked
// out once, from the count as it stood at the start.
template <unsigned CountAt, unsigned HeadAt, unsigned Stride, unsigned EntryAt>
void WalkTable([[maybe_unused]] void* self, [[maybe_unused]] void* argument) {
    if constexpr (CountAt == 0x04u && HeadAt == 0x00u && Stride == 4u && EntryAt == 0u) {
        asm volatile(
            ".intel_syntax noprefix\n\t"
            "mov eax, dword ptr fs:[0]\n\t"  // 0x005D2F40
            "push -1\n\t"  // 0x005D2F46
            "push offset %c[handler]\n\t"  // 0x005D2F48
            "push eax\n\t"  // 0x005D2F4D
            "mov eax, dword ptr [esp + 0x10]\n\t"  // 0x005D2F4E
            "mov dword ptr fs:[0], esp\n\t"  // 0x005D2F52
            "mov cl, byte ptr [eax + 4]\n\t"  // 0x005D2F59
            "sub esp, 8\n\t"  // 0x005D2F5C
            "test cl, 2\n\t"  // 0x005D2F5F
            "push ebx\n\t"  // 0x005D2F62
            "push esi\n\t"  // 0x005D2F63
            "mov esi, dword ptr [eax + 0xc]\n\t"  // 0x005D2F64
            "push edi\n\t"  // 0x005D2F67
            "je .Lresolvetable_005d2f40_005d2f6c_%=\n\t"  // 0x005D2F68
            "add esi, eax\n\t"  // 0x005D2F6A
            ".Lresolvetable_005d2f40_005d2f6c_%=:\n\t"
            "mov dword ptr [esp + 0x24], esi\n\t"  // 0x005D2F6C
            "mov dword ptr [esp + 0xc], esi\n\t"  // 0x005D2F70
            "xor edi, edi\n\t"  // 0x005D2F74
            "cmp esi, edi\n\t"  // 0x005D2F76
            "mov dword ptr [esp + 0x1c], edi\n\t"  // 0x005D2F78
            "je .Lresolvetable_005d2f40_005d2f8a_%=\n\t"  // 0x005D2F7C
            "mov eax, dword ptr [esp + 0x28]\n\t"  // 0x005D2F7E
            "push eax\n\t"  // 0x005D2F82
            "mov ecx, esi\n\t"  // 0x005D2F83
            "call " NFS_ASM_CODE(6098416) "\n\t"  // 0x005D2F85
            ".Lresolvetable_005d2f40_005d2f8a_%=:\n\t"
            "mov eax, dword ptr [esi + 4]\n\t"  // 0x005D2F8A
            "cmp eax, edi\n\t"  // 0x005D2F8D
            "lea ebx, [esi + eax*4 + 8]\n\t"  // 0x005D2F8F
            "mov dword ptr [esp + 0x1c], 0xffffffff\n\t"  // 0x005D2F93
            "mov dword ptr [esp + 0xc], ebx\n\t"  // 0x005D2F9B
            "mov dword ptr [esp + 0x24], edi\n\t"  // 0x005D2F9F
            "jbe .Lresolvetable_005d2f40_005d2fd6_%=\n\t"  // 0x005D2FA3
            ".Lresolvetable_005d2f40_005d2fa5_%=:\n\t"
            "lea ecx, [ebx + edi*4]\n\t"  // 0x005D2FA5
            "mov dword ptr [esp + 0x10], ecx\n\t"  // 0x005D2FA8
            "test ecx, ecx\n\t"  // 0x005D2FAC
            "mov dword ptr [esp + 0x1c], 1\n\t"  // 0x005D2FAE
            "je .Lresolvetable_005d2f40_005d2fc2_%=\n\t"  // 0x005D2FB6
            "mov edx, dword ptr [esp + 0x28]\n\t"  // 0x005D2FB8
            "push edx\n\t"  // 0x005D2FBC
            "call " NFS_ASM_CODE(6098416) "\n\t"  // 0x005D2FBD
            ".Lresolvetable_005d2f40_005d2fc2_%=:\n\t"
            "mov eax, dword ptr [esi + 4]\n\t"  // 0x005D2FC2
            "inc edi\n\t"  // 0x005D2FC5
            "cmp edi, eax\n\t"  // 0x005D2FC6
            "mov dword ptr [esp + 0x1c], 0xffffffff\n\t"  // 0x005D2FC8
            "mov dword ptr [esp + 0x24], edi\n\t"  // 0x005D2FD0
            "jb .Lresolvetable_005d2f40_005d2fa5_%=\n\t"  // 0x005D2FD4
            ".Lresolvetable_005d2f40_005d2fd6_%=:\n\t"
            "mov ecx, dword ptr [esp + 0x14]\n\t"  // 0x005D2FD6
            "pop edi\n\t"  // 0x005D2FDA
            "pop esi\n\t"  // 0x005D2FDB
            "pop ebx\n\t"  // 0x005D2FDC
            "mov dword ptr fs:[0], ecx\n\t"  // 0x005D2FDD
            "add esp, 0x14\n\t"  // 0x005D2FE4
            "ret\n\t"  // 0x005D2FE7
            NFS_ASM_ENTRY(8865936)  // 0x00874890: original native entry.
            "mov eax, dword ptr [ebp + 4]\n\t"  // 0x00874890
            "push eax\n\t"  // 0x00874893
            "mov ecx, dword ptr [ebp - 0x14]\n\t"  // 0x00874894
            "push ecx\n\t"  // 0x00874897
            "call " NFS_ASM_CODE(4198496) "\n\t"  // 0x00874898
            "add esp, 8\n\t"  // 0x0087489D
            "ret\n\t"  // 0x008748A0
            NFS_ASM_ENTRY(8865953)  // 0x008748A1: original native entry.
            "mov eax, dword ptr [ebp + 4]\n\t"  // 0x008748A1
            "mov ecx, dword ptr [ebp - 0x14]\n\t"  // 0x008748A4
            "lea edx, [ecx + eax*4]\n\t"  // 0x008748A7
            "push edx\n\t"  // 0x008748AA
            "mov eax, dword ptr [ebp - 0x10]\n\t"  // 0x008748AB
            "push eax\n\t"  // 0x008748AE
            "call " NFS_ASM_CODE(4198496) "\n\t"  // 0x008748AF
            "add esp, 8\n\t"  // 0x008748B4
            "ret\n\t"  // 0x008748B7
            ".att_syntax prefix"
            :
            : [handler] "i"(&platform::NativeCleanupHandler<kNarrowWalkCleanupPlan>)
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        __builtin_unreachable();
    } else if constexpr (CountAt == 0x00u && HeadAt == 0x04u && Stride == 8u && EntryAt == 4u) {
        asm volatile(
            ".intel_syntax noprefix\n\t"
            "mov eax, dword ptr fs:[0]\n\t"  // 0x005D3080
            "push -1\n\t"  // 0x005D3086
            "push offset %c[handler]\n\t"  // 0x005D3088
            "push eax\n\t"  // 0x005D308D
            "mov eax, dword ptr [esp + 0x10]\n\t"  // 0x005D308E
            "mov dword ptr fs:[0], esp\n\t"  // 0x005D3092
            "mov cl, byte ptr [eax + 4]\n\t"  // 0x005D3099
            "sub esp, 8\n\t"  // 0x005D309C
            "test cl, 2\n\t"  // 0x005D309F
            "push ebx\n\t"  // 0x005D30A2
            "push esi\n\t"  // 0x005D30A3
            "push edi\n\t"  // 0x005D30A4
            "mov edi, dword ptr [eax + 0xc]\n\t"  // 0x005D30A5
            "je .Lresolvetable_005d3080_005d30ac_%=\n\t"  // 0x005D30A8
            "add edi, eax\n\t"  // 0x005D30AA
            ".Lresolvetable_005d3080_005d30ac_%=:\n\t"
            "lea ecx, [edi + 4]\n\t"  // 0x005D30AC
            "mov dword ptr [esp + 0x24], edi\n\t"  // 0x005D30AF
            "mov dword ptr [esp + 0xc], ecx\n\t"  // 0x005D30B3
            "xor esi, esi\n\t"  // 0x005D30B7
            "cmp ecx, esi\n\t"  // 0x005D30B9
            "mov dword ptr [esp + 0x1c], esi\n\t"  // 0x005D30BB
            "je .Lresolvetable_005d3080_005d30cb_%=\n\t"  // 0x005D30BF
            "mov eax, dword ptr [esp + 0x28]\n\t"  // 0x005D30C1
            "push eax\n\t"  // 0x005D30C5
            "call " NFS_ASM_CODE(6098416) "\n\t"  // 0x005D30C6
            ".Lresolvetable_005d3080_005d30cb_%=:\n\t"
            "mov eax, dword ptr [edi]\n\t"  // 0x005D30CB
            "cmp eax, esi\n\t"  // 0x005D30CD
            "lea ebx, [edi + eax*4 + 8]\n\t"  // 0x005D30CF
            "mov dword ptr [esp + 0x1c], 0xffffffff\n\t"  // 0x005D30D3
            "mov dword ptr [esp + 0xc], ebx\n\t"  // 0x005D30DB
            "mov dword ptr [esp + 0x24], esi\n\t"  // 0x005D30DF
            "jbe .Lresolvetable_005d3080_005d3116_%=\n\t"  // 0x005D30E3
            ".Lresolvetable_005d3080_005d30e5_%=:\n\t"
            "lea ecx, [ebx + esi*8 + 4]\n\t"  // 0x005D30E5
            "mov dword ptr [esp + 0x10], ecx\n\t"  // 0x005D30E9
            "test ecx, ecx\n\t"  // 0x005D30ED
            "mov dword ptr [esp + 0x1c], 1\n\t"  // 0x005D30EF
            "je .Lresolvetable_005d3080_005d3103_%=\n\t"  // 0x005D30F7
            "mov edx, dword ptr [esp + 0x28]\n\t"  // 0x005D30F9
            "push edx\n\t"  // 0x005D30FD
            "call " NFS_ASM_CODE(6098416) "\n\t"  // 0x005D30FE
            ".Lresolvetable_005d3080_005d3103_%=:\n\t"
            "mov eax, dword ptr [edi]\n\t"  // 0x005D3103
            "inc esi\n\t"  // 0x005D3105
            "cmp esi, eax\n\t"  // 0x005D3106
            "mov dword ptr [esp + 0x1c], 0xffffffff\n\t"  // 0x005D3108
            "mov dword ptr [esp + 0x24], esi\n\t"  // 0x005D3110
            "jb .Lresolvetable_005d3080_005d30e5_%=\n\t"  // 0x005D3114
            ".Lresolvetable_005d3080_005d3116_%=:\n\t"
            "mov ecx, dword ptr [esp + 0x14]\n\t"  // 0x005D3116
            "pop edi\n\t"  // 0x005D311A
            "pop esi\n\t"  // 0x005D311B
            "pop ebx\n\t"  // 0x005D311C
            "mov dword ptr fs:[0], ecx\n\t"  // 0x005D311D
            "add esp, 0x14\n\t"  // 0x005D3124
            "ret\n\t"  // 0x005D3127
            NFS_ASM_ENTRY(8866048)  // 0x00874900: original native entry.
            "mov eax, dword ptr [ebp + 4]\n\t"  // 0x00874900
            "add eax, 4\n\t"  // 0x00874903
            "push eax\n\t"  // 0x00874906
            "mov ecx, dword ptr [ebp - 0x14]\n\t"  // 0x00874907
            "push ecx\n\t"  // 0x0087490A
            "call " NFS_ASM_CODE(4198496) "\n\t"  // 0x0087490B
            "add esp, 8\n\t"  // 0x00874910
            "ret\n\t"  // 0x00874913
            NFS_ASM_ENTRY(8866068)  // 0x00874914: original native entry.
            "mov eax, dword ptr [ebp + 4]\n\t"  // 0x00874914
            "mov ecx, dword ptr [ebp - 0x14]\n\t"  // 0x00874917
            "lea edx, [ecx + eax*8 + 4]\n\t"  // 0x0087491A
            "push edx\n\t"  // 0x0087491E
            "mov eax, dword ptr [ebp - 0x10]\n\t"  // 0x0087491F
            "push eax\n\t"  // 0x00874922
            "call " NFS_ASM_CODE(4198496) "\n\t"  // 0x00874923
            "add esp, 8\n\t"  // 0x00874928
            "ret\n\t"  // 0x0087492B
            ".att_syntax prefix"
            :
            : [handler] "i"(&platform::NativeCleanupHandler<kWideWalkCleanupPlan>)
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        __builtin_unreachable();
    } else {
        const unsigned char flags = At<unsigned char>(self, 0x04);
        unsigned char* table = At<unsigned char*>(self, 0x0c);
        if ((flags & 2u) != 0u) {
            table += reinterpret_cast<unsigned>(self);
        }

        unsigned char* const head = table + HeadAt;
        if (head != nullptr) {
            ::nfs::CodeAt<VisitFn>(0x005d0df0u)(head, argument);
        }

        unsigned count = At<unsigned>(table, CountAt);
        unsigned char* const first = table + count * 4u + 8u;
        if (count != 0u) {
            unsigned index = 0u;
            do {
                unsigned char* const entry = first + index * Stride + EntryAt;
                if (entry != nullptr) {
                    ::nfs::CodeAt<VisitFn>(0x005d0df0u)(entry, argument);
                }
                ++index;
                count = At<unsigned>(table, CountAt);
            } while (index < count);
        }
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005d2f40, (nfs::attrib::WalkTable<0x04u, 0x00u, 4u, 0u>));
NFS_DIAGNOSTIC_CODE(0x005d2f40, (nfs::attrib::WalkTable<0x04u, 0x00u, 4u, 0u>));
NFS_BIND_CODE(0x005d3080, (nfs::attrib::WalkTable<0x00u, 0x04u, 8u, 4u>));
NFS_DIAGNOSTIC_CODE(0x005d3080, (nfs::attrib::WalkTable<0x00u, 0x04u, 8u, 4u>));
