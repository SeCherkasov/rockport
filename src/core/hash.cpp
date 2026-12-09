#include "game/runtime/locale/characters.h"
#include "core/hash.h"

#include "core/hook.h"
#include "core/log.h"
#include "core/opaque.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs {
namespace {

// The three Jenkins mixing steps. The original unrolls them by hand and
// reorders independent subtractions, but the order of dependent operations matches.
inline void Mix(unsigned& a, unsigned& b, unsigned& c) {
    a -= b; a -= c; a ^= c >> 13;
    b -= c; b -= a; b ^= a << 8;
    c -= a; c -= b; c ^= b >> 13;
    a -= b; a -= c; a ^= c >> 12;
    b -= c; b -= a; b ^= a << 16;
    c -= a; c -= b; c ^= b >> 5;
    a -= b; a -= c; a ^= c >> 3;
    b -= c; b -= a; b ^= a << 10;
    c -= a; c -= b; c ^= b >> 15;
}

// Golden ratio: 2^32 / phi. The initial values of a and b.
constexpr unsigned kGoldenRatio = 0x9E3779B9u;

// The size of the original's stack buffer, kept exactly so that the length at
// which behaviour parts company with the original is the same number.
constexpr unsigned kLowerBufferSize = 256;

// Locale-sensitive case folding is shared with text parsing and archive names.
inline int ToLower(int c) {
    return ::nfs::runtime::LocaleCharacters::ToLower(c);
}

} // namespace

// 0x005CC240 is a separate original entry from HashString at 0x004519D0.
// Its empty path retains incoming ECX/EDX; its nonempty path replaces the
// true pointer argument with length and tail-jumps with pointer in EAX.
unsigned HashString_5cc240([[maybe_unused]] const char*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0x4]\n\t"  // 0x005CC240
        "test eax,eax\n\t"  // 0x005CC244
        "je L_hash_005cc240_005cc26b_%=\n\t"  // 0x005CC246
        "cmp BYTE PTR [eax],0x0\n\t"  // 0x005CC248
        "je L_hash_005cc240_005cc26b_%=\n\t"  // 0x005CC24B
        "mov ecx,eax\n\t"  // 0x005CC24D
        "push esi\n\t"  // 0x005CC24F
        "lea esi,[ecx+0x1]\n\t"  // 0x005CC250
        "L_hash_005cc240_005cc253_%=:\n\t"
        "mov dl,BYTE PTR [ecx]\n\t"  // 0x005CC253
        "inc ecx\n\t"  // 0x005CC255
        "test dl,dl\n\t"  // 0x005CC256
        "jne L_hash_005cc240_005cc253_%=\n\t"  // 0x005CC258
        "sub ecx,esi\n\t"  // 0x005CC25A
        "pop esi\n\t"  // 0x005CC25C
        "mov DWORD PTR [esp+0x4],ecx\n\t"  // 0x005CC25D
        "mov edx,0xabcdef00\n\t"  // 0x005CC261
        "jmp " NFS_ASM_CODE(6078608) "\n\t"  // 0x005CC266
        "L_hash_005cc240_005cc26b_%=:\n\t"
        "xor eax,eax\n\t"  // 0x005CC26B
        "ret\n\t"  // 0x005CC26D
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

unsigned NFS_REGPARM3 HashBufferSeeded([[maybe_unused]] unsigned,
                                       [[maybe_unused]] unsigned,
                                       [[maybe_unused]] const void*,
                                       [[maybe_unused]] unsigned) {
    // The original byte-read order and saved ECX word are physical parts of
    // this existing core: short inputs restore the pointer, long inputs pop
    // the final zero loop count. Its table uses this body's relocated labels.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ecx\n\t"  // 0x004517C0
        "mov edx,DWORD PTR [esp+0x8]\n\t"  // 0x004517C1
        "cmp edx,0xc\n\t"  // 0x004517C5
        "push ebx\n\t"  // 0x004517C8
        "push ebp\n\t"  // 0x004517C9
        "push esi\n\t"  // 0x004517CA
        "push edi\n\t"  // 0x004517CB
        "mov edi,0x9e3779b9\n\t"  // 0x004517CC
        "mov ebp,edx\n\t"  // 0x004517D1
        "mov ebx,edi\n\t"  // 0x004517D3
        "mov esi,eax\n\t"  // 0x004517D5
        "jb L_hash_004517c0_004518d0_%=\n\t"  // 0x004517D7
        "mov eax,0xaaaaaaab\n\t"  // 0x004517DD
        "mul edx\n\t"  // 0x004517E2
        "shr edx,0x3\n\t"  // 0x004517E4
        "mov DWORD PTR [esp+0x10],edx\n\t"  // 0x004517E7
        "jmp L_hash_004517c0_004517f0_%=\n\t"  // 0x004517EB
        "lea ecx,[ecx+0x0]\n\t"  // 0x004517ED
        "L_hash_004517c0_004517f0_%=:\n\t"
        "movzx eax,BYTE PTR [ecx+0x7]\n\t"  // 0x004517F0
        "movzx edx,BYTE PTR [ecx+0x6]\n\t"  // 0x004517F4
        "shl eax,0x8\n\t"  // 0x004517F8
        "add eax,edx\n\t"  // 0x004517FB
        "movzx edx,BYTE PTR [ecx+0x5]\n\t"  // 0x004517FD
        "shl eax,0x8\n\t"  // 0x00451801
        "add eax,edx\n\t"  // 0x00451804
        "movzx edx,BYTE PTR [ecx+0x4]\n\t"  // 0x00451806
        "add edx,edi\n\t"  // 0x0045180A
        "shl eax,0x8\n\t"  // 0x0045180C
        "lea edi,[edx+eax*1]\n\t"  // 0x0045180F
        "movzx eax,BYTE PTR [ecx+0xb]\n\t"  // 0x00451812
        "movzx edx,BYTE PTR [ecx+0xa]\n\t"  // 0x00451816
        "shl eax,0x8\n\t"  // 0x0045181A
        "add eax,edx\n\t"  // 0x0045181D
        "movzx edx,BYTE PTR [ecx+0x9]\n\t"  // 0x0045181F
        "shl eax,0x8\n\t"  // 0x00451823
        "add eax,edx\n\t"  // 0x00451826
        "movzx edx,BYTE PTR [ecx+0x8]\n\t"  // 0x00451828
        "add edx,esi\n\t"  // 0x0045182C
        "shl eax,0x8\n\t"  // 0x0045182E
        "lea esi,[edx+eax*1]\n\t"  // 0x00451831
        "movzx eax,BYTE PTR [ecx+0x3]\n\t"  // 0x00451834
        "movzx edx,BYTE PTR [ecx+0x2]\n\t"  // 0x00451838
        "shl eax,0x8\n\t"  // 0x0045183C
        "add eax,edx\n\t"  // 0x0045183F
        "movzx edx,BYTE PTR [ecx+0x1]\n\t"  // 0x00451841
        "shl eax,0x8\n\t"  // 0x00451845
        "add eax,edx\n\t"  // 0x00451848
        "movzx edx,BYTE PTR [ecx]\n\t"  // 0x0045184A
        "shl eax,0x8\n\t"  // 0x0045184D
        "add eax,edx\n\t"  // 0x00451850
        "sub eax,esi\n\t"  // 0x00451852
        "sub eax,edi\n\t"  // 0x00451854
        "sub edi,esi\n\t"  // 0x00451856
        "mov edx,esi\n\t"  // 0x00451858
        "shr edx,0xd\n\t"  // 0x0045185A
        "add eax,ebx\n\t"  // 0x0045185D
        "xor eax,edx\n\t"  // 0x0045185F
        "sub edi,eax\n\t"  // 0x00451861
        "mov edx,eax\n\t"  // 0x00451863
        "shl edx,0x8\n\t"  // 0x00451865
        "xor edi,edx\n\t"  // 0x00451868
        "sub esi,edi\n\t"  // 0x0045186A
        "sub esi,eax\n\t"  // 0x0045186C
        "mov edx,edi\n\t"  // 0x0045186E
        "shr edx,0xd\n\t"  // 0x00451870
        "xor esi,edx\n\t"  // 0x00451873
        "sub eax,esi\n\t"  // 0x00451875
        "sub eax,edi\n\t"  // 0x00451877
        "mov edx,esi\n\t"  // 0x00451879
        "shr edx,0xc\n\t"  // 0x0045187B
        "xor eax,edx\n\t"  // 0x0045187E
        "sub edi,esi\n\t"  // 0x00451880
        "sub edi,eax\n\t"  // 0x00451882
        "mov edx,eax\n\t"  // 0x00451884
        "shl edx,0x10\n\t"  // 0x00451886
        "xor edi,edx\n\t"  // 0x00451889
        "sub esi,edi\n\t"  // 0x0045188B
        "sub esi,eax\n\t"  // 0x0045188D
        "mov edx,edi\n\t"  // 0x0045188F
        "shr edx,0x5\n\t"  // 0x00451891
        "xor esi,edx\n\t"  // 0x00451894
        "sub eax,esi\n\t"  // 0x00451896
        "sub eax,edi\n\t"  // 0x00451898
        "mov edx,esi\n\t"  // 0x0045189A
        "shr edx,0x3\n\t"  // 0x0045189C
        "xor eax,edx\n\t"  // 0x0045189F
        "sub edi,esi\n\t"  // 0x004518A1
        "mov ebx,eax\n\t"  // 0x004518A3
        "shl eax,0xa\n\t"  // 0x004518A5
        "sub edi,ebx\n\t"  // 0x004518A8
        "xor edi,eax\n\t"  // 0x004518AA
        "mov eax,DWORD PTR [esp+0x10]\n\t"  // 0x004518AC
        "sub esi,edi\n\t"  // 0x004518B0
        "mov edx,edi\n\t"  // 0x004518B2
        "sub esi,ebx\n\t"  // 0x004518B4
        "shr edx,0xf\n\t"  // 0x004518B6
        "xor esi,edx\n\t"  // 0x004518B9
        "add ecx,0xc\n\t"  // 0x004518BB
        "sub ebp,0xc\n\t"  // 0x004518BE
        "dec eax\n\t"  // 0x004518C1
        "mov DWORD PTR [esp+0x10],eax\n\t"  // 0x004518C2
        "jne L_hash_004517c0_004517f0_%=\n\t"  // 0x004518C6
        "mov edx,DWORD PTR [esp+0x18]\n\t"  // 0x004518CC
        "L_hash_004517c0_004518d0_%=:\n\t"
        "add esi,edx\n\t"  // 0x004518D0
        "dec ebp\n\t"  // 0x004518D2
        "cmp ebp,0xa\n\t"  // 0x004518D3
        "ja L_hash_004517c0_0045193b_%=\n\t"  // 0x004518D6
        "jmp DWORD PTR [ebp*4+L_hash_004517c0_table_%=]\n\t"  // 0x004518D8
        "L_hash_004517c0_004518df_%=:\n\t"
        "movzx eax,BYTE PTR [ecx+0xa]\n\t"  // 0x004518DF
        "shl eax,0x18\n\t"  // 0x004518E3
        "add esi,eax\n\t"  // 0x004518E6
        "L_hash_004517c0_004518e8_%=:\n\t"
        "movzx edx,BYTE PTR [ecx+0x9]\n\t"  // 0x004518E8
        "shl edx,0x10\n\t"  // 0x004518EC
        "add esi,edx\n\t"  // 0x004518EF
        "L_hash_004517c0_004518f1_%=:\n\t"
        "movzx eax,BYTE PTR [ecx+0x8]\n\t"  // 0x004518F1
        "shl eax,0x8\n\t"  // 0x004518F5
        "add esi,eax\n\t"  // 0x004518F8
        "L_hash_004517c0_004518fa_%=:\n\t"
        "movzx edx,BYTE PTR [ecx+0x7]\n\t"  // 0x004518FA
        "shl edx,0x18\n\t"  // 0x004518FE
        "add edi,edx\n\t"  // 0x00451901
        "L_hash_004517c0_00451903_%=:\n\t"
        "movzx eax,BYTE PTR [ecx+0x6]\n\t"  // 0x00451903
        "shl eax,0x10\n\t"  // 0x00451907
        "add edi,eax\n\t"  // 0x0045190A
        "L_hash_004517c0_0045190c_%=:\n\t"
        "movzx edx,BYTE PTR [ecx+0x5]\n\t"  // 0x0045190C
        "shl edx,0x8\n\t"  // 0x00451910
        "add edi,edx\n\t"  // 0x00451913
        "L_hash_004517c0_00451915_%=:\n\t"
        "movzx eax,BYTE PTR [ecx+0x4]\n\t"  // 0x00451915
        "add edi,eax\n\t"  // 0x00451919
        "L_hash_004517c0_0045191b_%=:\n\t"
        "movzx edx,BYTE PTR [ecx+0x3]\n\t"  // 0x0045191B
        "shl edx,0x18\n\t"  // 0x0045191F
        "add ebx,edx\n\t"  // 0x00451922
        "L_hash_004517c0_00451924_%=:\n\t"
        "movzx eax,BYTE PTR [ecx+0x2]\n\t"  // 0x00451924
        "shl eax,0x10\n\t"  // 0x00451928
        "add ebx,eax\n\t"  // 0x0045192B
        "L_hash_004517c0_0045192d_%=:\n\t"
        "movzx edx,BYTE PTR [ecx+0x1]\n\t"  // 0x0045192D
        "shl edx,0x8\n\t"  // 0x00451931
        "add ebx,edx\n\t"  // 0x00451934
        "L_hash_004517c0_00451936_%=:\n\t"
        "movzx eax,BYTE PTR [ecx]\n\t"  // 0x00451936
        "add ebx,eax\n\t"  // 0x00451939
        "L_hash_004517c0_0045193b_%=:\n\t"
        "sub ebx,esi\n\t"  // 0x0045193B
        "sub ebx,edi\n\t"  // 0x0045193D
        "sub edi,esi\n\t"  // 0x0045193F
        "mov ecx,esi\n\t"  // 0x00451941
        "shr ecx,0xd\n\t"  // 0x00451943
        "xor ebx,ecx\n\t"  // 0x00451946
        "sub edi,ebx\n\t"  // 0x00451948
        "mov edx,ebx\n\t"  // 0x0045194A
        "shl edx,0x8\n\t"  // 0x0045194C
        "xor edi,edx\n\t"  // 0x0045194F
        "sub esi,edi\n\t"  // 0x00451951
        "sub esi,ebx\n\t"  // 0x00451953
        "mov eax,edi\n\t"  // 0x00451955
        "shr eax,0xd\n\t"  // 0x00451957
        "xor esi,eax\n\t"  // 0x0045195A
        "sub ebx,esi\n\t"  // 0x0045195C
        "sub ebx,edi\n\t"  // 0x0045195E
        "sub edi,esi\n\t"  // 0x00451960
        "mov ecx,esi\n\t"  // 0x00451962
        "shr ecx,0xc\n\t"  // 0x00451964
        "xor ebx,ecx\n\t"  // 0x00451967
        "sub edi,ebx\n\t"  // 0x00451969
        "mov edx,ebx\n\t"  // 0x0045196B
        "shl edx,0x10\n\t"  // 0x0045196D
        "xor edi,edx\n\t"  // 0x00451970
        "sub esi,edi\n\t"  // 0x00451972
        "mov eax,edi\n\t"  // 0x00451974
        "sub esi,ebx\n\t"  // 0x00451976
        "shr eax,0x5\n\t"  // 0x00451978
        "xor esi,eax\n\t"  // 0x0045197B
        "mov eax,esi\n\t"  // 0x0045197D
        "sub ebx,eax\n\t"  // 0x0045197F
        "sub ebx,edi\n\t"  // 0x00451981
        "mov ecx,eax\n\t"  // 0x00451983
        "sub edi,eax\n\t"  // 0x00451985
        "shr ecx,0x3\n\t"  // 0x00451987
        "xor ebx,ecx\n\t"  // 0x0045198A
        "sub edi,ebx\n\t"  // 0x0045198C
        "mov edx,ebx\n\t"  // 0x0045198E
        "shl edx,0xa\n\t"  // 0x00451990
        "xor edi,edx\n\t"  // 0x00451993
        "sub eax,edi\n\t"  // 0x00451995
        "sub eax,ebx\n\t"  // 0x00451997
        "shr edi,0xf\n\t"  // 0x00451999
        "xor eax,edi\n\t"  // 0x0045199C
        "pop edi\n\t"  // 0x0045199E
        "pop esi\n\t"  // 0x0045199F
        "pop ebp\n\t"  // 0x004519A0
        "pop ebx\n\t"  // 0x004519A1
        "pop ecx\n\t"  // 0x004519A2
        "ret\n\t"  // 0x004519A3
        "L_hash_004517c0_table_%=:\n\t"  // 0x004519A4
        ".long L_hash_004517c0_00451936_%=\n\t"  // remaining 1
        ".long L_hash_004517c0_0045192d_%=\n\t"  // remaining 2
        ".long L_hash_004517c0_00451924_%=\n\t"  // remaining 3
        ".long L_hash_004517c0_0045191b_%=\n\t"  // remaining 4
        ".long L_hash_004517c0_00451915_%=\n\t"  // remaining 5
        ".long L_hash_004517c0_0045190c_%=\n\t"  // remaining 6
        ".long L_hash_004517c0_00451903_%=\n\t"  // remaining 7
        ".long L_hash_004517c0_004518fa_%=\n\t"  // remaining 8
        ".long L_hash_004517c0_004518f1_%=\n\t"  // remaining 9
        ".long L_hash_004517c0_004518e8_%=\n\t"  // remaining 10
        ".long L_hash_004517c0_004518df_%=\n\t"  // remaining 11
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

unsigned HashString([[maybe_unused]] const char*) {
    // Preserve the true incoming length publication, partial DL traversal,
    // and direct tail frame of the existing 0x004519D0 entry.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x4]\n\t"  // 0x004519D0
        "test ecx,ecx\n\t"  // 0x004519D4
        "je L_hash_004519d0_004519fb_%=\n\t"  // 0x004519D6
        "cmp BYTE PTR [ecx],0x0\n\t"  // 0x004519D8
        "je L_hash_004519d0_004519fb_%=\n\t"  // 0x004519DB
        "mov eax,ecx\n\t"  // 0x004519DD
        "push esi\n\t"  // 0x004519DF
        "lea esi,[eax+0x1]\n\t"  // 0x004519E0
        "L_hash_004519d0_004519e3_%=:\n\t"
        "mov dl,BYTE PTR [eax]\n\t"  // 0x004519E3
        "inc eax\n\t"  // 0x004519E5
        "test dl,dl\n\t"  // 0x004519E6
        "jne L_hash_004519d0_004519e3_%=\n\t"  // 0x004519E8
        "sub eax,esi\n\t"  // 0x004519EA
        "pop esi\n\t"  // 0x004519EC
        "mov DWORD PTR [esp+0x4],eax\n\t"  // 0x004519ED
        "mov eax,0xabcdef00\n\t"  // 0x004519F1
        "jmp " NFS_ASM_CODE(4528064) "\n\t"  // 0x004519F6
        "L_hash_004519d0_004519fb_%=:\n\t"
        "xor eax,eax\n\t"  // 0x004519FB
        "ret\n\t"  // 0x004519FD
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

unsigned HashBuffer(const void* data, unsigned length) {
    if (data == nullptr || length == 0) {
        return 0;
    }
    // The asm core physically returns; hide its unreachable C++ tail from GCC.
    return ::nfs::Opaque(&HashBufferSeeded)(kHashSeed, 0, data, length);
}

unsigned HashStringLower(const char* text) {
    // No null check, deliberately: see the note in the header.
    if (*text == '\0') {
        return 0;
    }

    char lower[kLowerBufferSize];
    unsigned length = 0;
    while (text[length] != '\0' && length < kLowerBufferSize - 1) {
        // The original widens the byte with movsx, so bytes above 0x7F reach
        // tolower as negative ints. Names in the game are ASCII, but the sign
        // extension is what it does, so it is what we do.
        lower[length] = static_cast<char>(ToLower(static_cast<signed char>(text[length])));
        ++length;
    }
    lower[length] = '\0';

    if (text[length] != '\0') {
        LogWarn("HashStringLower: имя длиннее %u символов, обрезано: \"%.32s...\"",
                kLowerBufferSize - 1, text);
    }
    return ::nfs::Opaque(&HashBufferSeeded)(kHashSeed, 0, lower, length);
}

unsigned NFS_REGPARM3 HashBufferSwapped([[maybe_unused]] const void*,
                                        [[maybe_unused]] unsigned,
                                        [[maybe_unused]] unsigned,
                                        [[maybe_unused]] unsigned) {
    // This existing 0x005CC090 core has its own register replies and read order.
    // The true length word and four saved registers use the original frame;
    // the inline table points at this body's relocated labels.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"  // 0x005CC090
        "push ebp\n\t"  // 0x005CC091
        "push esi\n\t"  // 0x005CC092
        "mov ebx,eax\n\t"  // 0x005CC093
        "mov eax,DWORD PTR [esp+0x10]\n\t"  // 0x005CC095
        "cmp eax,0xc\n\t"  // 0x005CC099
        "mov ecx,0x9e3779b9\n\t"  // 0x005CC09C
        "push edi\n\t"  // 0x005CC0A1
        "mov ebp,eax\n\t"  // 0x005CC0A2
        "mov edi,ecx\n\t"  // 0x005CC0A4
        "mov esi,edx\n\t"  // 0x005CC0A6
        "jb L_hash_005cc090_005cc132_%=\n\t"  // 0x005CC0A8
        "mov eax,0xaaaaaaab\n\t"  // 0x005CC0AE
        "mul ebp\n\t"  // 0x005CC0B3
        "shr edx,0x3\n\t"  // 0x005CC0B5
        "L_hash_005cc090_005cc0b8_%=:\n\t"
        "add ecx,DWORD PTR [ebx+0x4]\n\t"  // 0x005CC0B8
        "add esi,DWORD PTR [ebx+0x8]\n\t"  // 0x005CC0BB
        "mov eax,DWORD PTR [ebx]\n\t"  // 0x005CC0BE
        "sub eax,esi\n\t"  // 0x005CC0C0
        "sub eax,ecx\n\t"  // 0x005CC0C2
        "add eax,edi\n\t"  // 0x005CC0C4
        "sub ecx,esi\n\t"  // 0x005CC0C6
        "mov edi,esi\n\t"  // 0x005CC0C8
        "shr edi,0xd\n\t"  // 0x005CC0CA
        "xor eax,edi\n\t"  // 0x005CC0CD
        "sub ecx,eax\n\t"  // 0x005CC0CF
        "mov edi,eax\n\t"  // 0x005CC0D1
        "shl edi,0x8\n\t"  // 0x005CC0D3
        "xor ecx,edi\n\t"  // 0x005CC0D6
        "sub esi,ecx\n\t"  // 0x005CC0D8
        "sub esi,eax\n\t"  // 0x005CC0DA
        "mov edi,ecx\n\t"  // 0x005CC0DC
        "shr edi,0xd\n\t"  // 0x005CC0DE
        "xor esi,edi\n\t"  // 0x005CC0E1
        "sub eax,esi\n\t"  // 0x005CC0E3
        "sub eax,ecx\n\t"  // 0x005CC0E5
        "mov edi,esi\n\t"  // 0x005CC0E7
        "shr edi,0xc\n\t"  // 0x005CC0E9
        "xor eax,edi\n\t"  // 0x005CC0EC
        "sub ecx,esi\n\t"  // 0x005CC0EE
        "sub ecx,eax\n\t"  // 0x005CC0F0
        "mov edi,eax\n\t"  // 0x005CC0F2
        "shl edi,0x10\n\t"  // 0x005CC0F4
        "xor ecx,edi\n\t"  // 0x005CC0F7
        "sub esi,ecx\n\t"  // 0x005CC0F9
        "sub esi,eax\n\t"  // 0x005CC0FB
        "mov edi,ecx\n\t"  // 0x005CC0FD
        "shr edi,0x5\n\t"  // 0x005CC0FF
        "xor esi,edi\n\t"  // 0x005CC102
        "sub eax,esi\n\t"  // 0x005CC104
        "sub eax,ecx\n\t"  // 0x005CC106
        "mov edi,esi\n\t"  // 0x005CC108
        "shr edi,0x3\n\t"  // 0x005CC10A
        "xor eax,edi\n\t"  // 0x005CC10D
        "sub ecx,esi\n\t"  // 0x005CC10F
        "mov edi,eax\n\t"  // 0x005CC111
        "shl eax,0xa\n\t"  // 0x005CC113
        "sub ecx,edi\n\t"  // 0x005CC116
        "xor ecx,eax\n\t"  // 0x005CC118
        "sub esi,ecx\n\t"  // 0x005CC11A
        "mov eax,ecx\n\t"  // 0x005CC11C
        "sub esi,edi\n\t"  // 0x005CC11E
        "shr eax,0xf\n\t"  // 0x005CC120
        "xor esi,eax\n\t"  // 0x005CC123
        "add ebx,0xc\n\t"  // 0x005CC125
        "sub ebp,0xc\n\t"  // 0x005CC128
        "dec edx\n\t"  // 0x005CC12B
        "jne L_hash_005cc090_005cc0b8_%=\n\t"  // 0x005CC12C
        "mov eax,DWORD PTR [esp+0x14]\n\t"  // 0x005CC12E
        "L_hash_005cc090_005cc132_%=:\n\t"
        "add esi,eax\n\t"  // 0x005CC132
        "dec ebp\n\t"  // 0x005CC134
        "cmp ebp,0xa\n\t"  // 0x005CC135
        "ja L_hash_005cc090_005cc19d_%=\n\t"  // 0x005CC138
        "jmp DWORD PTR [ebp*4+L_hash_005cc090_table_%=]\n\t"  // 0x005CC13A
        "L_hash_005cc090_005cc141_%=:\n\t"
        "movzx edx,BYTE PTR [ebx+0xa]\n\t"  // 0x005CC141
        "shl edx,0x18\n\t"  // 0x005CC145
        "add esi,edx\n\t"  // 0x005CC148
        "L_hash_005cc090_005cc14a_%=:\n\t"
        "movzx eax,BYTE PTR [ebx+0x9]\n\t"  // 0x005CC14A
        "shl eax,0x10\n\t"  // 0x005CC14E
        "add esi,eax\n\t"  // 0x005CC151
        "L_hash_005cc090_005cc153_%=:\n\t"
        "movzx edx,BYTE PTR [ebx+0x8]\n\t"  // 0x005CC153
        "shl edx,0x8\n\t"  // 0x005CC157
        "add esi,edx\n\t"  // 0x005CC15A
        "L_hash_005cc090_005cc15c_%=:\n\t"
        "movzx eax,BYTE PTR [ebx+0x7]\n\t"  // 0x005CC15C
        "shl eax,0x18\n\t"  // 0x005CC160
        "add ecx,eax\n\t"  // 0x005CC163
        "L_hash_005cc090_005cc165_%=:\n\t"
        "movzx edx,BYTE PTR [ebx+0x6]\n\t"  // 0x005CC165
        "shl edx,0x10\n\t"  // 0x005CC169
        "add ecx,edx\n\t"  // 0x005CC16C
        "L_hash_005cc090_005cc16e_%=:\n\t"
        "movzx eax,BYTE PTR [ebx+0x5]\n\t"  // 0x005CC16E
        "shl eax,0x8\n\t"  // 0x005CC172
        "add ecx,eax\n\t"  // 0x005CC175
        "L_hash_005cc090_005cc177_%=:\n\t"
        "movzx edx,BYTE PTR [ebx+0x4]\n\t"  // 0x005CC177
        "add ecx,edx\n\t"  // 0x005CC17B
        "L_hash_005cc090_005cc17d_%=:\n\t"
        "movzx eax,BYTE PTR [ebx+0x3]\n\t"  // 0x005CC17D
        "shl eax,0x18\n\t"  // 0x005CC181
        "add edi,eax\n\t"  // 0x005CC184
        "L_hash_005cc090_005cc186_%=:\n\t"
        "movzx edx,BYTE PTR [ebx+0x2]\n\t"  // 0x005CC186
        "shl edx,0x10\n\t"  // 0x005CC18A
        "add edi,edx\n\t"  // 0x005CC18D
        "L_hash_005cc090_005cc18f_%=:\n\t"
        "movzx eax,BYTE PTR [ebx+0x1]\n\t"  // 0x005CC18F
        "shl eax,0x8\n\t"  // 0x005CC193
        "add edi,eax\n\t"  // 0x005CC196
        "L_hash_005cc090_005cc198_%=:\n\t"
        "movzx edx,BYTE PTR [ebx]\n\t"  // 0x005CC198
        "add edi,edx\n\t"  // 0x005CC19B
        "L_hash_005cc090_005cc19d_%=:\n\t"
        "sub edi,esi\n\t"  // 0x005CC19D
        "sub edi,ecx\n\t"  // 0x005CC19F
        "sub ecx,esi\n\t"  // 0x005CC1A1
        "mov eax,esi\n\t"  // 0x005CC1A3
        "shr eax,0xd\n\t"  // 0x005CC1A5
        "xor edi,eax\n\t"  // 0x005CC1A8
        "sub ecx,edi\n\t"  // 0x005CC1AA
        "mov edx,edi\n\t"  // 0x005CC1AC
        "shl edx,0x8\n\t"  // 0x005CC1AE
        "xor ecx,edx\n\t"  // 0x005CC1B1
        "sub esi,ecx\n\t"  // 0x005CC1B3
        "sub esi,edi\n\t"  // 0x005CC1B5
        "mov eax,ecx\n\t"  // 0x005CC1B7
        "shr eax,0xd\n\t"  // 0x005CC1B9
        "xor esi,eax\n\t"  // 0x005CC1BC
        "sub edi,esi\n\t"  // 0x005CC1BE
        "sub edi,ecx\n\t"  // 0x005CC1C0
        "mov edx,esi\n\t"  // 0x005CC1C2
        "shr edx,0xc\n\t"  // 0x005CC1C4
        "xor edi,edx\n\t"  // 0x005CC1C7
        "sub ecx,esi\n\t"  // 0x005CC1C9
        "sub ecx,edi\n\t"  // 0x005CC1CB
        "mov eax,edi\n\t"  // 0x005CC1CD
        "shl eax,0x10\n\t"  // 0x005CC1CF
        "xor ecx,eax\n\t"  // 0x005CC1D2
        "sub esi,ecx\n\t"  // 0x005CC1D4
        "mov edx,ecx\n\t"  // 0x005CC1D6
        "sub esi,edi\n\t"  // 0x005CC1D8
        "shr edx,0x5\n\t"  // 0x005CC1DA
        "xor esi,edx\n\t"  // 0x005CC1DD
        "mov eax,esi\n\t"  // 0x005CC1DF
        "sub edi,eax\n\t"  // 0x005CC1E1
        "sub edi,ecx\n\t"  // 0x005CC1E3
        "mov edx,eax\n\t"  // 0x005CC1E5
        "shr edx,0x3\n\t"  // 0x005CC1E7
        "xor edi,edx\n\t"  // 0x005CC1EA
        "sub ecx,eax\n\t"  // 0x005CC1EC
        "mov edx,edi\n\t"  // 0x005CC1EE
        "sub ecx,edi\n\t"  // 0x005CC1F0
        "shl edx,0xa\n\t"  // 0x005CC1F2
        "xor ecx,edx\n\t"  // 0x005CC1F5
        "sub eax,ecx\n\t"  // 0x005CC1F7
        "sub eax,edi\n\t"  // 0x005CC1F9
        "pop edi\n\t"  // 0x005CC1FB
        "pop esi\n\t"  // 0x005CC1FC
        "shr ecx,0xf\n\t"  // 0x005CC1FD
        "pop ebp\n\t"  // 0x005CC200
        "xor eax,ecx\n\t"  // 0x005CC201
        "pop ebx\n\t"  // 0x005CC203
        "ret\n\t"  // 0x005CC204
        "lea ecx,[ecx+0x0]\n\t"  // 0x005CC205
        "L_hash_005cc090_table_%=:\n\t"  // 0x005CC208
        ".long L_hash_005cc090_005cc198_%=\n\t"  // remainder 1
        ".long L_hash_005cc090_005cc18f_%=\n\t"  // remainder 2
        ".long L_hash_005cc090_005cc186_%=\n\t"  // remainder 3
        ".long L_hash_005cc090_005cc17d_%=\n\t"  // remainder 4
        ".long L_hash_005cc090_005cc177_%=\n\t"  // remainder 5
        ".long L_hash_005cc090_005cc16e_%=\n\t"  // remainder 6
        ".long L_hash_005cc090_005cc165_%=\n\t"  // remainder 7
        ".long L_hash_005cc090_005cc15c_%=\n\t"  // remainder 8
        ".long L_hash_005cc090_005cc153_%=\n\t"  // remainder 9
        ".long L_hash_005cc090_005cc14a_%=\n\t"  // remainder 10
        ".long L_hash_005cc090_005cc141_%=\n\t"  // remainder 11
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// Keep the existing 0x005CC270 registration on its original register core.
template <unsigned Entry>
unsigned HashBufferForEntry(const void* data, unsigned length);

template <>
unsigned HashBufferForEntry<0x005cc270>(const void* data, unsigned length) {
    if (data == nullptr || length == 0) {
        return 0;
    }
    // The original passes data in EAX, the seed in EDX, and length in ECX
    // and on the stack. The core overwrites incoming ECX before reading it.
    // Opaque keeps this call returning despite the core's unreachable asm tail.
    return ::nfs::Opaque(&HashBufferSwapped)(data, kHashSeed, length, length);
}

unsigned HashBufferWithSeed(const void* data, unsigned length, unsigned initial) {
    if (data == nullptr || length == 0) {
        return 0;
    }
    // This entry calls the swapped register core at 0x005CC090.
    // Keep a returning C++ call despite the core's unreachable asm tail.
    return ::nfs::Opaque(&HashBufferSwapped)(data, initial, 0, length);
}

HashedName* NFS_THISCALL HashedNameInit(HashedName* self, const char* text,
                                        unsigned extra) {
    if (text == nullptr || *text == '\0') {
        self->hash = 0;
    } else {
        unsigned length = 0;
        while (text[length] != '\0') {
            ++length;
        }
        self->hash = ::nfs::Opaque(&HashBufferSwapped)(text, kHashSeed, 0, length);
    }
    self->unknown_04 = extra;
    return self;
}

}  // namespace nfs

NFS_BIND_CODE(0x004517c0, nfs::HashBufferSeeded);
NFS_DIAGNOSTIC_CODE(0x004517c0, nfs::HashBufferSeeded);
NFS_BIND_CODE(0x004519d0, nfs::HashString);
NFS_DIAGNOSTIC_CODE(0x004519d0, nfs::HashString);
NFS_BIND_CODE(0x00451a00, nfs::HashBuffer);
NFS_DIAGNOSTIC_CODE(0x00451a00, nfs::HashBuffer);
NFS_BIND_CODE(0x004549b0, nfs::HashStringLower);
NFS_DIAGNOSTIC_CODE(0x004549b0, nfs::HashStringLower);

// Keep diagnostic identities for the original copies and the type-name relay.
// Native callers use HashString directly; no duplicate linker entries remain.
NFS_DIAGNOSTIC_CODE(0x00454640, nfs::HashString);
// Native type-name relay jumps directly to the same hash entry.
NFS_DIAGNOSTIC_CODE(0x00626c90, nfs::HashString);
NFS_DIAGNOSTIC_CODE(0x00454830, nfs::HashString);
NFS_DIAGNOSTIC_CODE(0x00454860, nfs::HashString);
NFS_DIAGNOSTIC_CODE(0x00454890, nfs::HashString);
NFS_DIAGNOSTIC_CODE(0x00455c10, nfs::HashString);

// The second original family uses a different assignment of registers and
// its own core at 0x005CC090. Arithmetic equivalence does not make these
// physical entries interchangeable.
//
// 0x005CC240 has its own physical entry and tail target; it is not an alias
// of 0x004519D0. HashBufferSwapped's connected physical reply remains separate.
NFS_BIND_CODE(0x005cc240, nfs::HashString_5cc240);
NFS_DIAGNOSTIC_CODE(0x005cc240, nfs::HashString_5cc240);
NFS_BIND_CODE(0x005cc270, nfs::HashBufferForEntry<0x005cc270>);
NFS_DIAGNOSTIC_CODE(0x005cc270, nfs::HashBufferForEntry<0x005cc270>);
NFS_BIND_CODE(0x005cc2a0, nfs::HashBufferWithSeed);
NFS_DIAGNOSTIC_CODE(0x005cc2a0, nfs::HashBufferWithSeed);
NFS_BIND_CODE(0x005cc090, nfs::HashBufferSwapped);
NFS_DIAGNOSTIC_CODE(0x005cc090, nfs::HashBufferSwapped);

NFS_BIND_CODE(0x005ccc40, nfs::HashedNameInit);
NFS_DIAGNOSTIC_CODE(0x005ccc40, nfs::HashedNameInit);
NFS_BIND_CODE(0x005ccc90, nfs::HashedNameInit);
NFS_DIAGNOSTIC_CODE(0x005ccc90, nfs::HashedNameInit);
NFS_BIND_CODE(0x005ccce0, nfs::HashedNameInit);
NFS_DIAGNOSTIC_CODE(0x005ccce0, nfs::HashedNameInit);

// The duplicate buffer hash also has only a diagnostic entry.
NFS_DIAGNOSTIC_CODE(0x00454670, nfs::HashBuffer);
