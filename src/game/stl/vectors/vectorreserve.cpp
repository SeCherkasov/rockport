#include "game/memory/pools/fast_memory.h"
#include "game/containers/word_range.h"
#include "game/stl/vectors/vector.h"
#include "platform/native_frame_unwind.h"

#include "game/stl/legacy/xlen.h"
#include "game/runtime/exceptions/cxx_exception_record.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// Compatibility entries; the 77fdf0 native exception frame remains below.

namespace nfs::stl {
namespace {
// The copy as the ones that are not ours yet are called: three arguments read,
// the vector and the tag ignored.
using TaggedFn = void*(void*, void*, void*, void*, void*);

// Six of the copies below are one body of ours standing at six addresses, so
// the name alone would send all six instantiations to the same place. The
// original makes a plain `call` at each of them, and the call has to land on
// whatever stands at that address -- our body today, a neighbouring plugin's
// patch tomorrow -- so each traits struct names its own.
}  // namespace

template <class T>
void NFS_THISCALL Reserve(Vector* self, unsigned count) {
    self->Reserve<T>(count);
}

// 0X00438650 -> xlen 0X00435840, copy 0X00425DF0 (наша)
struct Res_438650 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};

void NFS_THISCALL ReservePointerVector(Vector* self, unsigned count) {
    self->Reserve<Res_438650>(count);
}
// 0X00438920 -> xlen 0X00435B20, copy 0X0041E250 (наша)
struct Res_438920 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0X00438A20 -> xlen 0X00435B90, copy 0X0041E280 (наша)
struct Res_438a20 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0X00438DA0 -> xlen 0X00435CE0, copy 0X00425E80 (наша)
struct Res_438da0 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0X00438EA0 -> xlen 0X00435D50, copy 0X00425EB0 (наша)
struct Res_438ea0 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0X006474C0 -> xlen 0X00616B20, copy 0X006400C0 (наша)
struct Res_6474c0 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x004F9E40 -> xlen 0x004F9D90, copy 0x004EB4A0 (наша)
struct Res_4f9e40 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x005F1A10 -> xlen 0x005EF710, copy 0x005E7A90 (наша)
struct Res_5f1a10 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x005F2090 -> xlen 0x005EF780, copy 0x005E7AC0 (наша)
struct Res_5f2090 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x005F2190 -> xlen 0x005EF7F0, copy 0x005E7AF0 (наша)
struct Res_5f2190 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x005F2350 -> xlen 0x005EFA10, copy 0x005EAF90 (наша)
struct Res_5f2350 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x00619A70 -> xlen 0x006167E0, copy 0x0060D650 (наша)
struct Res_619a70 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x00619B70 -> xlen 0x00616850, copy 0x00611160 (наша)
struct Res_619b70 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x006FAF50 -> xlen 0x006FA050, copy 0x006F08C0 (наша)
struct Res_6faf50 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x00711D30 -> xlen 0x00710150, copy 0x00706C30 (наша)
struct Res_711d30 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x00711E30 -> xlen 0x007101C0, copy 0x00706C60 (наша)
struct Res_711e30 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x00712180 -> xlen 0x00710280, copy 0x00706CE0 (наша)
struct Res_712180 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x007124F0 -> xlen 0x00710590, copy 0x007092A0 (наша)
struct Res_7124f0 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x007125F0 -> xlen 0x00710600, copy 0x00706D40 (наша)
struct Res_7125f0 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x0075DA90 -> xlen 0x0075C950, copy 0x00754A00 (наша)
struct Res_75da90 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x0075DF10 -> xlen 0x0075CB70, copy 0x00754A30 (наша)
struct Res_75df10 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x0077FAB0 -> xlen 0x0077D510, copy 0x0077A650 (наша)
struct Res_77fab0 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x0077FCF0 -> xlen 0x0077D5F0, copy 0x007727F0 (наша)
struct Res_77fcf0 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};
// 0x0077FDF0 -> xlen 0x0077D660, copy 0x00772820 (наша)
struct Res_77fdf0 {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return ::nfs::containers::CopyWords(first, last, dest);
    }
};

// 0x0077FDF0: this instance keeps its original five-word copy call,
// vector publication order and catch-all frame. Other instances stay generic.
template <>
void NFS_THISCALL Reserve<Res_77fdf0>([[maybe_unused]] Vector* self,
                                    [[maybe_unused]] unsigned count) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"  // 0x0077FDF0
        "mov ebp,esp\n\t"  // 0x0077FDF1
        "push 0xffffffff\n\t"  // 0x0077FDF3
        "push offset " NFS_ASM_CODE(8920864) "\n\t"  // 0x0077FDF5
        "mov eax,fs:0x0\n\t"  // 0x0077FDFA
        "push eax\n\t"  // 0x0077FE00
        "mov DWORD PTR fs:0x0,esp\n\t"  // 0x0077FE01
        "sub esp,0xc\n\t"  // 0x0077FE08
        "mov edx,DWORD PTR [ebp+0x8]\n\t"  // 0x0077FE0B
        "cmp edx,0x3fffffff\n\t"  // 0x0077FE0E
        "push ebx\n\t"  // 0x0077FE14
        "push esi\n\t"  // 0x0077FE15
        "push edi\n\t"  // 0x0077FE16
        "mov esi,ecx\n\t"  // 0x0077FE17
        "mov DWORD PTR [ebp-0x10],esp\n\t"  // 0x0077FE19
        "mov DWORD PTR [ebp-0x18],esi\n\t"  // 0x0077FE1C
        "jbe L_reserve77fdf0_0077fe26_%=\n\t"  // 0x0077FE1F
        "call " NFS_ASM_CODE(7853664) "\n\t"  // 0x0077FE21
        "L_reserve77fdf0_0077fe26_%=:\n\t"
        "mov ecx,DWORD PTR [esi+0x4]\n\t"  // 0x0077FE26
        "xor ebx,ebx\n\t"  // 0x0077FE29
        "cmp ecx,ebx\n\t"  // 0x0077FE2B
        "jne L_reserve77fdf0_0077fe33_%=\n\t"  // 0x0077FE2D
        "xor eax,eax\n\t"  // 0x0077FE2F
        "jmp L_reserve77fdf0_0077fe3b_%=\n\t"  // 0x0077FE31
        "L_reserve77fdf0_0077fe33_%=:\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"  // 0x0077FE33
        "sub eax,ecx\n\t"  // 0x0077FE36
        "sar eax,0x2\n\t"  // 0x0077FE38
        "L_reserve77fdf0_0077fe3b_%=:\n\t"
        "cmp eax,edx\n\t"  // 0x0077FE3B
        "jae L_reserve77fdf0_0077febd_%=\n\t"  // 0x0077FE3D
        "cmp edx,ebx\n\t"  // 0x0077FE3F
        "je L_reserve77fdf0_0077fe5a_%=\n\t"  // 0x0077FE41
        "push ebx\n\t"  // 0x0077FE43
        "lea eax,[edx*4+0x0]\n\t"  // 0x0077FE44
        "push eax\n\t"  // 0x0077FE4B
        "mov ecx,offset " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"  // 0x0077FE4C
        "call " NFS_ASM_CODE(6105552) "\n\t"  // 0x0077FE51
        "mov edi,eax\n\t"  // 0x0077FE56
        "jmp L_reserve77fdf0_0077fe5c_%=\n\t"  // 0x0077FE58
        "L_reserve77fdf0_0077fe5a_%=:\n\t"
        "xor edi,edi\n\t"  // 0x0077FE5A
        "L_reserve77fdf0_0077fe5c_%=:\n\t"
        "mov edx,DWORD PTR [ebp+0x8]\n\t"  // 0x0077FE5C
        "mov eax,DWORD PTR [esi+0x8]\n\t"  // 0x0077FE5F
        "mov ecx,DWORD PTR [esi+0x4]\n\t"  // 0x0077FE62
        "push edx\n\t"  // 0x0077FE65
        "push esi\n\t"  // 0x0077FE66
        "push edi\n\t"  // 0x0077FE67
        "push eax\n\t"  // 0x0077FE68
        "push ecx\n\t"  // 0x0077FE69
        "mov DWORD PTR [ebp-0x14],edi\n\t"  // 0x0077FE6A
        "mov DWORD PTR [ebp-0x4],ebx\n\t"  // 0x0077FE6D
        "call %c[copyWords]\n\t"  // 0x0077FE70
        "mov eax,DWORD PTR [esi+0x4]\n\t"  // 0x0077FE75
        "add esp,0x14\n\t"  // 0x0077FE78
        "cmp eax,ebx\n\t"  // 0x0077FE7B
        "mov DWORD PTR [ebp-0x4],0xffffffff\n\t"  // 0x0077FE7D
        "je L_reserve77fdf0_0077fe8e_%=\n\t"  // 0x0077FE84
        "mov ebx,DWORD PTR [esi+0x8]\n\t"  // 0x0077FE86
        "sub ebx,eax\n\t"  // 0x0077FE89
        "sar ebx,0x2\n\t"  // 0x0077FE8B
        "L_reserve77fdf0_0077fe8e_%=:\n\t"
        "test eax,eax\n\t"  // 0x0077FE8E
        "je L_reserve77fdf0_0077feab_%=\n\t"  // 0x0077FE90
        "mov ecx,DWORD PTR [esi+0xc]\n\t"  // 0x0077FE92
        "sub ecx,eax\n\t"  // 0x0077FE95
        "sar ecx,0x2\n\t"  // 0x0077FE97
        "push 0x0\n\t"  // 0x0077FE9A
        "shl ecx,0x2\n\t"  // 0x0077FE9C
        "push ecx\n\t"  // 0x0077FE9F
        "push eax\n\t"  // 0x0077FEA0
        "mov ecx,offset " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"  // 0x0077FEA1
        "call " NFS_ASM_CODE(6095728) "\n\t"  // 0x0077FEA6
        "L_reserve77fdf0_0077feab_%=:\n\t"
        "mov edx,DWORD PTR [ebp+0x8]\n\t"  // 0x0077FEAB
        "lea eax,[edi+edx*4]\n\t"  // 0x0077FEAE
        "lea ecx,[edi+ebx*4]\n\t"  // 0x0077FEB1
        "mov DWORD PTR [esi+0xc],eax\n\t"  // 0x0077FEB4
        "mov DWORD PTR [esi+0x8],ecx\n\t"  // 0x0077FEB7
        "mov DWORD PTR [esi+0x4],edi\n\t"  // 0x0077FEBA
        "L_reserve77fdf0_0077febd_%=:\n\t"
        "mov ecx,DWORD PTR [ebp-0xc]\n\t"  // 0x0077FEBD
        "pop edi\n\t"  // 0x0077FEC0
        "pop esi\n\t"  // 0x0077FEC1
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x0077FEC2
        "pop ebx\n\t"  // 0x0077FEC9
        "mov esp,ebp\n\t"  // 0x0077FECA
        "pop ebp\n\t"  // 0x0077FECC
        "ret 0x4\n\t"  // 0x0077FECD
        NFS_ASM_ENTRY(7864016)  // 0x0077FED0: original borrowed-frame entry.
        "mov edx,DWORD PTR [ebp+0x8]\n\t"  // 0x0077FED0
        "mov eax,DWORD PTR [ebp-0x14]\n\t"  // 0x0077FED3
        "mov ecx,DWORD PTR [ebp-0x18]\n\t"  // 0x0077FED6
        "push edx\n\t"  // 0x0077FED9
        "push eax\n\t"  // 0x0077FEDA
        "call " NFS_ASM_CODE(7774000) "\n\t"  // 0x0077FEDB
        "push 0x0\n\t"  // 0x0077FEE0
        "push 0x0\n\t"  // 0x0077FEE2
        "call " NFS_RAISE_CXX_EXCEPTION_SYMBOL "\n\t"  // 0x0077FEE4
        "int3\n\t"  // 0x0077FEE9
        "int3\n\t"  // 0x0077FEEA
        "int3\n\t"  // 0x0077FEEB
        "int3\n\t"  // 0x0077FEEC
        "int3\n\t"  // 0x0077FEED
        "int3\n\t"  // 0x0077FEEE
        "int3\n\t"  // 0x0077FEEF
        NFS_ASM_ENTRY(8920864)  // 0x00881F20: original borrowed-frame entry.
        "mov eax,offset " NFS_ASM_AT(rdata_008E5F0C, +0x34, 0x008e5f40) "\n\t"  // 0x00881F20
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x00881F25
        ".att_syntax prefix"
        :
        : [copyWords] "i"(&::nfs::containers::CopyWords)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00438650, nfs::stl::ReservePointerVector);
NFS_DIAGNOSTIC_CODE(0x00438650, nfs::stl::ReservePointerVector);
NFS_BIND_CODE(0x00438920, nfs::stl::Reserve<nfs::stl::Res_438920>);
NFS_DIAGNOSTIC_CODE(0x00438920, nfs::stl::Reserve<nfs::stl::Res_438920>);
NFS_BIND_CODE(0x00438a20, nfs::stl::Reserve<nfs::stl::Res_438a20>);
NFS_DIAGNOSTIC_CODE(0x00438a20, nfs::stl::Reserve<nfs::stl::Res_438a20>);
NFS_BIND_CODE(0x00438da0, nfs::stl::Reserve<nfs::stl::Res_438da0>);
NFS_DIAGNOSTIC_CODE(0x00438da0, nfs::stl::Reserve<nfs::stl::Res_438da0>);
NFS_BIND_CODE(0x00438ea0, nfs::stl::Reserve<nfs::stl::Res_438ea0>);
NFS_DIAGNOSTIC_CODE(0x00438ea0, nfs::stl::Reserve<nfs::stl::Res_438ea0>);
NFS_BIND_CODE(0x006474c0, nfs::stl::Reserve<nfs::stl::Res_6474c0>);
NFS_DIAGNOSTIC_CODE(0x006474c0, nfs::stl::Reserve<nfs::stl::Res_6474c0>);
NFS_BIND_CODE(0x004f9e40, nfs::stl::Reserve<nfs::stl::Res_4f9e40>);
NFS_DIAGNOSTIC_CODE(0x004f9e40, nfs::stl::Reserve<nfs::stl::Res_4f9e40>);
NFS_BIND_CODE(0x005f1a10, nfs::stl::Reserve<nfs::stl::Res_5f1a10>);
NFS_DIAGNOSTIC_CODE(0x005f1a10, nfs::stl::Reserve<nfs::stl::Res_5f1a10>);
NFS_BIND_CODE(0x005f2090, nfs::stl::Reserve<nfs::stl::Res_5f2090>);
NFS_DIAGNOSTIC_CODE(0x005f2090, nfs::stl::Reserve<nfs::stl::Res_5f2090>);
NFS_BIND_CODE(0x005f2190, nfs::stl::Reserve<nfs::stl::Res_5f2190>);
NFS_DIAGNOSTIC_CODE(0x005f2190, nfs::stl::Reserve<nfs::stl::Res_5f2190>);
NFS_BIND_CODE(0x005f2350, nfs::stl::Reserve<nfs::stl::Res_5f2350>);
NFS_DIAGNOSTIC_CODE(0x005f2350, nfs::stl::Reserve<nfs::stl::Res_5f2350>);
NFS_BIND_CODE(0x00619a70, nfs::stl::Reserve<nfs::stl::Res_619a70>);
NFS_DIAGNOSTIC_CODE(0x00619a70, nfs::stl::Reserve<nfs::stl::Res_619a70>);
NFS_BIND_CODE(0x00619b70, nfs::stl::Reserve<nfs::stl::Res_619b70>);
NFS_DIAGNOSTIC_CODE(0x00619b70, nfs::stl::Reserve<nfs::stl::Res_619b70>);
NFS_BIND_CODE(0x006faf50, nfs::stl::Reserve<nfs::stl::Res_6faf50>);
NFS_DIAGNOSTIC_CODE(0x006faf50, nfs::stl::Reserve<nfs::stl::Res_6faf50>);
NFS_BIND_CODE(0x00711d30, nfs::stl::Reserve<nfs::stl::Res_711d30>);
NFS_DIAGNOSTIC_CODE(0x00711d30, nfs::stl::Reserve<nfs::stl::Res_711d30>);
NFS_BIND_CODE(0x00711e30, nfs::stl::Reserve<nfs::stl::Res_711e30>);
NFS_DIAGNOSTIC_CODE(0x00711e30, nfs::stl::Reserve<nfs::stl::Res_711e30>);
NFS_BIND_CODE(0x00712180, nfs::stl::Reserve<nfs::stl::Res_712180>);
NFS_DIAGNOSTIC_CODE(0x00712180, nfs::stl::Reserve<nfs::stl::Res_712180>);
NFS_BIND_CODE(0x007124f0, nfs::stl::Reserve<nfs::stl::Res_7124f0>);
NFS_DIAGNOSTIC_CODE(0x007124f0, nfs::stl::Reserve<nfs::stl::Res_7124f0>);
NFS_BIND_CODE(0x007125f0, nfs::stl::Reserve<nfs::stl::Res_7125f0>);
NFS_DIAGNOSTIC_CODE(0x007125f0, nfs::stl::Reserve<nfs::stl::Res_7125f0>);
NFS_BIND_CODE(0x0075da90, nfs::stl::Reserve<nfs::stl::Res_75da90>);
NFS_DIAGNOSTIC_CODE(0x0075da90, nfs::stl::Reserve<nfs::stl::Res_75da90>);
NFS_BIND_CODE(0x0075df10, nfs::stl::Reserve<nfs::stl::Res_75df10>);
NFS_DIAGNOSTIC_CODE(0x0075df10, nfs::stl::Reserve<nfs::stl::Res_75df10>);
NFS_BIND_CODE(0x0077fab0, nfs::stl::Reserve<nfs::stl::Res_77fab0>);
NFS_DIAGNOSTIC_CODE(0x0077fab0, nfs::stl::Reserve<nfs::stl::Res_77fab0>);
NFS_BIND_CODE(0x0077fcf0, nfs::stl::Reserve<nfs::stl::Res_77fcf0>);
NFS_DIAGNOSTIC_CODE(0x0077fcf0, nfs::stl::Reserve<nfs::stl::Res_77fcf0>);
NFS_BIND_CODE(0x0077fdf0, nfs::stl::Reserve<nfs::stl::Res_77fdf0>);
NFS_DIAGNOSTIC_CODE(0x0077fdf0, nfs::stl::Reserve<nfs::stl::Res_77fdf0>);
