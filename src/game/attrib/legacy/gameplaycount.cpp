#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/attrib/original_data/objects.h"





// How many collection references one gameplay collection reaches, counting its
// parents.
//
// The class is "gameplay" -- 0x5CEA9D46, which data/hash_names.txt resolves and
// which twenty-three push sites in the image agree on. The walk is over the
// chain of collections of that class, starting at the name the caller gives and
// stepping up through the parent of each; every attribute of every level whose
// VALUE TYPE is named "GCollectionKey" adds to the answer, and the attribute
// 0x916E0E78 of the starting collection is counted once at the top.
//
// The type is asked for by name rather than by hash and that is the original's
// doing: 0x005E5421 turns the entry's small type index back into a hash,
// 0x005E5429 looks the descriptor up in the database and 0x005E5437 compares
// the descriptor's name against the literal at 0x008A3A04. "GCollectionKey"
// hashes to 0x6CD4B70A and is not in the value-handler table at 0x008F66E4 at
// all -- see the note on CollectionRef in attrib.h -- so a comparison against
// the hash would not have worked and the original does not attempt one.
//
// The native MSVC frame below retains the original four unwind states and
// their distinct cleanup entries. SEH crossing this frame owns the same root,
// level and cursor records that the normal cleanup path releases.

namespace nfs::attrib {

// The native walker calls these local cleanup entries with the original EBP.
extern void ReleaseRootHandleOnUnwind() __asm__(NFS_ASM_CODE(8868288));
extern void DestroyLevelHandleOnUnwind() __asm__(NFS_ASM_CODE(8868296));
extern void ReleaseLevelHandleOnUnwind() __asm__(NFS_ASM_CODE(8868304));
extern void ReleaseKeyCursorOnUnwind() __asm__(NFS_ASM_CODE(8868312));

namespace {
constexpr platform::NativeCleanupStep kGameplayKeyCleanupSteps[] = {
    {-1, &ReleaseRootHandleOnUnwind},
    {0, &DestroyLevelHandleOnUnwind},
    {0, &ReleaseLevelHandleOnUnwind},
    {2, &ReleaseKeyCursorOnUnwind},
};
constexpr platform::NativeCleanupPlan kGameplayKeyCleanupPlan{kGameplayKeyCleanupSteps};
}  // namespace

// 0x005E5330, cdecl, one stack argument, bare `ret`.
//
// The count starts as the number of values the starting collection holds under
// 0x916E0E78 and grows by one for every "GCollectionKey" attribute found on the
// way up -- or by that attribute's element count when the class says the field
// is an array, which is the bit the field description keeps at +0x0E.
//
// Three details of the original are load-bearing and are written out rather
// than tidied:
//
//  * the handle bound at the top is asked for its count BEFORE the walk and
//    never again, while each level of the walk gets a handle of its own;
//  * the key the iterator produced is compared against 0x916E0E78 only AFTER a
//    cursor has been stood on it (0x005E53F8 comes before 0x005E53FD), so the
//    cursor is made and released even for the key that is not counted;
//  * the parent's name is taken from the level handle before that handle is
//    released, and it is the name -- not the collection -- that carries the
//    walk on, so each level is looked up in the class afresh.
unsigned CountGameplayCollectionKeys_5e5330([[maybe_unused]] unsigned collection_key) {
    // Native MSVC states retain the root, level and cursor cleanup ownership.
    // Preserve the existing zero-key/empty-cursor gates and level-base fallback.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"  // 0x005E5330
        "push offset %c[handler]\n\t"  // 0x005E5332
        "mov eax, DWORD PTR fs:[0]\n\t"  // 0x005E5337
        "push eax\n\t"  // 0x005E533D
        "mov DWORD PTR fs:[0], esp\n\t"  // 0x005E533E
        "sub esp, 0x44\n\t"  // 0x005E5345
        "mov ecx,DWORD PTR [" NFS_ASM_AT(data_0090DCBC, +0x0, 0x0090dcbc) "]\n\t"  // 0x005E5348
        "push ebp\n\t"  // 0x005E534E
        "push esi\n\t"  // 0x005E534F
        "push edi\n\t"  // 0x005E5350
        "push 0x5cea9d46\n\t"  // 0x005E5351
        "call " NFS_ASM_CODE(4545472) "\n\t"  // 0x005E5356
        "mov esi, DWORD PTR [esp + 0x60]\n\t"  // 0x005E535B
        "push 0\n\t"  // 0x005E535F
        "push 0\n\t"  // 0x005E5361
        "push esi\n\t"  // 0x005E5363
        "lea ecx, [esp + 0x48]\n\t"  // 0x005E5364
        "mov edi, eax\n\t"  // 0x005E5368
        "call " NFS_ASM_CODE(6169984) "\n\t"  // 0x005E536A
        "lea ecx, [esp + 0x3c]\n\t"  // 0x005E536F
        "mov DWORD PTR [esp + 0x58], 0\n\t"  // 0x005E5373
        "call " NFS_ASM_CODE(6134448) "\n\t"  // 0x005E537B
        "test esi, esi\n\t"  // 0x005E5380
        "mov ebp, eax\n\t"  // 0x005E5382
        "je .Lgameplaycount_005e54a6_%=\n\t"  // 0x005E5384
        "push ebx\n\t"  // 0x005E538A
        "mov ebx, 1\n\t"  // 0x005E538B
        ".Lgameplaycount_005e5390_%=:\n\t"
        "push 0\n\t"  // 0x005E5390
        "push 0\n\t"  // 0x005E5392
        "push esi\n\t"  // 0x005E5394
        "push 0x5cea9d46\n\t"  // 0x005E5395
        "call " NFS_ASM_CODE(4546512) "\n\t"  // 0x005E539A
        "add esp, 8\n\t"  // 0x005E539F
        "push eax\n\t"  // 0x005E53A2
        "lea ecx, [esp + 0x38]\n\t"  // 0x005E53A3
        "call " NFS_ASM_CODE(4531072) "\n\t"  // 0x005E53A7
        "mov eax, DWORD PTR [esp + 0x34]\n\t"  // 0x005E53AC
        "test eax, eax\n\t"  // 0x005E53B0
        "mov BYTE PTR [esp + 0x5c], bl\n\t"  // 0x005E53B2
        "jne .Lgameplaycount_005e53c6_%=\n\t"  // 0x005E53B6
        "push 8\n\t"  // 0x005E53B8
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x005E53BA
        "add esp, 4\n\t"  // 0x005E53BF
        "mov DWORD PTR [esp + 0x34], eax\n\t"  // 0x005E53C2
        ".Lgameplaycount_005e53c6_%=:\n\t"
        "lea eax, [esp + 0x10]\n\t"  // 0x005E53C6
        "push eax\n\t"  // 0x005E53CA
        "lea ecx, [esp + 0x30]\n\t"  // 0x005E53CB
        "mov BYTE PTR [esp + 0x60], 2\n\t"  // 0x005E53CF
        "call " NFS_ASM_CODE(4540400) "\n\t"  // 0x005E53D4
        "lea esp, [esp]\n\t"  // 0x005E53D9
        ".Lgameplaycount_005e53e0_%=:\n\t"
        "mov eax, DWORD PTR [esp + 0x10]\n\t"  // 0x005E53E0
        "test eax, eax\n\t"  // 0x005E53E4
        "je .Lgameplaycount_005e5484_%=\n\t"  // 0x005E53E6
        "push eax\n\t"  // 0x005E53EC
        "lea ecx, [esp + 0x20]\n\t"  // 0x005E53ED
        "push ecx\n\t"  // 0x005E53F1
        "lea ecx, [esp + 0x34]\n\t"  // 0x005E53F2
        "mov esi, eax\n\t"  // 0x005E53F6
        "call " NFS_ASM_CODE(4540096) "\n\t"  // 0x005E53F8
        "cmp esi, 0x916e0e78\n\t"  // 0x005E53FD
        "mov BYTE PTR [esp + 0x5c], 3\n\t"  // 0x005E5403
        "lea ecx, [esp + 0x1c]\n\t"  // 0x005E5408
        "je .Lgameplaycount_005e546c_%=\n\t"  // 0x005E540C
        "call " NFS_ASM_CODE(4533328) "\n\t"  // 0x005E540E
        "test al, al\n\t"  // 0x005E5413
        "je .Lgameplaycount_005e5468_%=\n\t"  // 0x005E5415
        "mov esi,DWORD PTR [" NFS_ASM_AT(data_0090DCBC, +0x0, 0x0090dcbc) "]\n\t"  // 0x005E5417
        "lea ecx, [esp + 0x1c]\n\t"  // 0x005E541D
        "call " NFS_ASM_CODE(4556384) "\n\t"  // 0x005E5421
        "push eax\n\t"  // 0x005E5426
        "mov ecx, esi\n\t"  // 0x005E5427
        "call " NFS_ASM_CODE(4551920) "\n\t"  // 0x005E5429
        "mov eax, DWORD PTR [eax + 4]\n\t"  // 0x005E542E
        "push offset " NFS_ASM_AT(rdata_008A3A04, +0x0, 0x008a3a04) "\n\t"  // 0x005E5431
        "push eax\n\t"  // 0x005E5436
        "call " NFS_ASM_CODE(4590880) "\n\t"  // 0x005E5437
        "add esp, 8\n\t"  // 0x005E543C
        "test eax, eax\n\t"  // 0x005E543F
        "jne .Lgameplaycount_005e5468_%=\n\t"  // 0x005E5441
        "lea ecx, [esp + 0x1c]\n\t"  // 0x005E5443
        "call " NFS_ASM_CODE(4533504) "\n\t"  // 0x005E5447
        "push eax\n\t"  // 0x005E544C
        "mov ecx, edi\n\t"  // 0x005E544D
        "call " NFS_ASM_CODE(4551552) "\n\t"  // 0x005E544F
        "test BYTE PTR [eax + 0xe], bl\n\t"  // 0x005E5454
        "je .Lgameplaycount_005e5464_%=\n\t"  // 0x005E5457
        "lea ecx, [esp + 0x1c]\n\t"  // 0x005E5459
        "call " NFS_ASM_CODE(4533568) "\n\t"  // 0x005E545D
        "jmp .Lgameplaycount_005e5466_%=\n\t"  // 0x005E5462
        ".Lgameplaycount_005e5464_%=:\n\t"
        "mov eax, ebx\n\t"  // 0x005E5464
        ".Lgameplaycount_005e5466_%=:\n\t"
        "add ebp, eax\n\t"  // 0x005E5466
        ".Lgameplaycount_005e5468_%=:\n\t"
        "lea ecx, [esp + 0x1c]\n\t"  // 0x005E5468
        ".Lgameplaycount_005e546c_%=:\n\t"
        "mov BYTE PTR [esp + 0x5c], 2\n\t"  // 0x005E546C
        "call " NFS_ASM_CODE(4533200) "\n\t"  // 0x005E5471
        "lea ecx, [esp + 0x10]\n\t"  // 0x005E5476
        "call " NFS_ASM_CODE(4539328) "\n\t"  // 0x005E547A
        "jmp .Lgameplaycount_005e53e0_%=\n\t"  // 0x005E547F
        ".Lgameplaycount_005e5484_%=:\n\t"
        "lea ecx, [esp + 0x2c]\n\t"  // 0x005E5484
        "call " NFS_ASM_CODE(4540064) "\n\t"  // 0x005E5488
        "lea ecx, [esp + 0x2c]\n\t"  // 0x005E548D
        "mov esi, eax\n\t"  // 0x005E5491
        "mov BYTE PTR [esp + 0x5c], 0\n\t"  // 0x005E5493
        "call " NFS_ASM_CODE(4564016) "\n\t"  // 0x005E5498
        "test esi, esi\n\t"  // 0x005E549D
        "jne .Lgameplaycount_005e5390_%=\n\t"  // 0x005E549F
        "pop ebx\n\t"  // 0x005E54A5
        ".Lgameplaycount_005e54a6_%=:\n\t"
        "lea ecx, [esp + 0x3c]\n\t"  // 0x005E54A6
        "mov DWORD PTR [esp + 0x58], 0xffffffff\n\t"  // 0x005E54AA
        "call " NFS_ASM_CODE(4564016) "\n\t"  // 0x005E54B2
        "mov ecx, DWORD PTR [esp + 0x50]\n\t"  // 0x005E54B7
        "pop edi\n\t"  // 0x005E54BB
        "pop esi\n\t"  // 0x005E54BC
        "mov eax, ebp\n\t"  // 0x005E54BD
        "pop ebp\n\t"  // 0x005E54BF
        "mov DWORD PTR fs:[0], ecx\n\t"  // 0x005E54C0
        "add esp, 0x50\n\t"  // 0x005E54C7
        "ret \n\t"  // 0x005E54CA
        NFS_ASM_ENTRY(8868288)  // 0x008751C0: original unwind action.
        "lea ecx,[ebp-0x20]\n\t"
        "jmp " NFS_ASM_CODE(6132944) "\n\t"
        NFS_ASM_ENTRY(8868296)  // 0x008751C8: original unwind action.
        "lea ecx,[ebp-0x34]\n\t"
        "jmp " NFS_ASM_CODE(4564016) "\n\t"
        NFS_ASM_ENTRY(8868304)  // 0x008751D0: original unwind action.
        "lea ecx,[ebp-0x34]\n\t"
        "jmp " NFS_ASM_CODE(6132944) "\n\t"
        NFS_ASM_ENTRY(8868312)  // 0x008751D8: original unwind action.
        "lea ecx,[ebp-0x44]\n\t"
        "jmp " NFS_ASM_CODE(4533200) "\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kGameplayKeyCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e5330, nfs::attrib::CountGameplayCollectionKeys_5e5330);
NFS_DIAGNOSTIC_CODE(0x005e5330, nfs::attrib::CountGameplayCollectionKeys_5e5330);
