#include "game/memory/pools/fast_memory.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/sim/activity.h"
#include "game/sim/object.h"
#include "game/ai/goals/goal.h"
#include "game/message/queues/actionqueue.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/aiperpvehicle.h"
#include "game/ai/vehicles/aivehiclehuman.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "platform/native_frame_unwind.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::ai {
void NFS_THISCALL AICopManager_UpdatePatrols(void* self);
void NFS_THISCALL ApplyBreakerZones_42e930(void* self);
void NFS_THISCALL Destroy_403ed0(void* self);
void NFS_THISCALL Destroy_432060(void* self);
void NFS_THISCALL UpdateRoadBlocks_439ee0(void* self);
void NFS_THISCALL UpdateSpawnRequests_42e8d0(void* self);
}  // namespace nfs::ai
namespace nfs::attrib {
void NFS_THISCALL AIVehicle_SetGoal(void* self, const unsigned* wanted);
}  // namespace nfs::attrib
namespace nfs::message {
void NFS_THISCALL AICopManager_UpdatePursuits(void* self);
void NFS_THISCALL Destroy_6466b0(void* self);
}  // namespace nfs::message
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::ai {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004331F0: native four-state destructor frame; THIS self, no stack words.
// Keep the saved-self EH cell, sequential instance reads and all four NULL gates.
// Attribute and PID slots remain uncleared. Dynamic allocator and deep callees
// retain their original raw transport; their wider publication graph is separate.
void NFS_THISCALL Destroy_4331f0([[maybe_unused]] void* self) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0x6a,0xff\n\t"  // 0x004331F0: push -1
        ".byte 0x68\n\t"  // 0x004331F2: push 0x8687e3
        ".long " NFS_ASM_CODE(8816611) "\n\t"
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"  // 0x004331F7: mov eax, dword ptr fs:[0]
        ".byte 0x50\n\t"  // 0x004331FD: push eax
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"  // 0x004331FE: mov dword ptr fs:[0], esp
        ".byte 0x83,0xec,0x10\n\t"  // 0x00433205: sub esp, 0x10
        ".byte 0x53\n\t"  // 0x00433208: push ebx
        ".byte 0x55\n\t"  // 0x00433209: push ebp
        ".byte 0x56\n\t"  // 0x0043320A: push esi
        ".byte 0x8b,0xf1\n\t"  // 0x0043320B: mov esi, ecx
        ".byte 0x8d,0x9e,0x58,0x07,0x00,0x00\n\t"  // 0x0043320D: lea ebx, [esi + 0x758]
        ".byte 0x8d,0xae,0x6c,0x07,0x00,0x00\n\t"  // 0x00433213: lea ebp, [esi + 0x76c]
        ".byte 0x57\n\t"  // 0x00433219: push edi
        ".byte 0x89,0x74,0x24,0x1c\n\t"  // 0x0043321A: mov dword ptr [esp + 0x1c], esi
        ".byte 0xc7,0x06\n\t"  // 0x0043321E: mov dword ptr [esi], 0x892398
        ".long " NFS_ASM_AT(rdata_0089223C, +0x0, 0x0089223c) "+348" "\n\t"
        ".byte 0xc7,0x46,0x08\n\t"  // 0x00433224: mov dword ptr [esi + 8], 0x892390
        ".long " NFS_ASM_AT(rdata_0089223C, +0x0, 0x0089223c) "+340" "\n\t"
        ".byte 0xc7,0x46,0x4c\n\t"  // 0x0043322B: mov dword ptr [esi + 0x4c], 0x8922b8
        ".long " NFS_ASM_AT(rdata_0089223C, +0x0, 0x0089223c) "+124" "\n\t"
        ".byte 0xc7,0x46,0x54\n\t"  // 0x00433232: mov dword ptr [esi + 0x54], 0x8922b0
        ".long " NFS_ASM_AT(rdata_0089223C, +0x0, 0x0089223c) "+116" "\n\t"
        ".byte 0xc7,0x03\n\t"  // 0x00433239: mov dword ptr [ebx], 0x892250
        ".long " NFS_ASM_AT(rdata_0089223C, +0x0, 0x0089223c) "+20" "\n\t"
        ".byte 0xc7,0x86,0x60,0x07,0x00,0x00\n\t"  // 0x0043323F: mov dword ptr [esi + 0x760], 0x892244
        ".long " NFS_ASM_AT(rdata_0089223C, +0x0, 0x0089223c) "+8" "\n\t"
        ".byte 0xc7,0x45,0x00\n\t"  // 0x00433249: mov dword ptr [ebp], 0x89223c
        ".long " NFS_ASM_AT(rdata_0089223C, +0x0, 0x0089223c) "\n\t"
        ".byte 0x8b,0xbe,0x98,0x07,0x00,0x00\n\t"  // 0x00433250: mov edi, dword ptr [esi + 0x798]
        ".byte 0x85,0xff\n\t"  // 0x00433256: test edi, edi
        ".byte 0xc7,0x44,0x24,0x28,0x03,0x00,0x00,0x00\n\t"  // 0x00433258: mov dword ptr [esp + 0x28], 3
        ".byte 0x74\n\t"  // 0x00433260: je 0x433285
        ".byte L_cleanup_00433285_%=-(.+1)\n\t"
        ".byte 0x8b,0xcf\n\t"  // 0x00433262: mov ecx, edi
        "call " NFS_ASM_CODE(4564016) "\n\t"  // 0x00433264: call 0x45a430
        ".byte 0x6a,0x00\n\t"  // 0x00433269: push 0
        ".byte 0x6a,0x14\n\t"  // 0x0043326B: push 0x14
        "call %P[account]\n\t"  // 0x0043326D: call 0x452880
        ".byte 0x8b,0x0d\n\t"  // 0x00433272: mov ecx, dword ptr [0x8f7ea8]
        ".long " NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) "\n\t"
        ".byte 0x8b,0x01\n\t"  // 0x00433278: mov eax, dword ptr [ecx]
        ".byte 0x83,0xc4,0x08\n\t"  // 0x0043327A: add esp, 8
        ".byte 0x6a,0x00\n\t"  // 0x0043327D: push 0
        ".byte 0x6a,0x14\n\t"  // 0x0043327F: push 0x14
        ".byte 0x57\n\t"  // 0x00433281: push edi
        ".byte 0xff,0x50,0x04\n\t"  // 0x00433282: call dword ptr [eax + 4]
        "L_cleanup_00433285_%=:\n\t"
        ".byte 0x8b,0xbe,0x9c,0x07,0x00,0x00\n\t"  // 0x00433285: mov edi, dword ptr [esi + 0x79c]
        ".byte 0x85,0xff\n\t"  // 0x0043328B: test edi, edi
        ".byte 0x74\n\t"  // 0x0043328D: je 0x4332b2
        ".byte L_cleanup_004332b2_%=-(.+1)\n\t"
        ".byte 0x8b,0xcf\n\t"  // 0x0043328F: mov ecx, edi
        "call " NFS_ASM_CODE(4564016) "\n\t"  // 0x00433291: call 0x45a430
        ".byte 0x6a,0x00\n\t"  // 0x00433296: push 0
        ".byte 0x6a,0x14\n\t"  // 0x00433298: push 0x14
        "call %P[account]\n\t"  // 0x0043329A: call 0x452880
        ".byte 0x8b,0x0d\n\t"  // 0x0043329F: mov ecx, dword ptr [0x8f7ea8]
        ".long " NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) "\n\t"
        ".byte 0x8b,0x11\n\t"  // 0x004332A5: mov edx, dword ptr [ecx]
        ".byte 0x83,0xc4,0x08\n\t"  // 0x004332A7: add esp, 8
        ".byte 0x6a,0x00\n\t"  // 0x004332AA: push 0
        ".byte 0x6a,0x14\n\t"  // 0x004332AC: push 0x14
        ".byte 0x57\n\t"  // 0x004332AE: push edi
        ".byte 0xff,0x52,0x04\n\t"  // 0x004332AF: call dword ptr [edx + 4]
        "L_cleanup_004332b2_%=:\n\t"
        ".byte 0x8b,0xbe,0xa0,0x07,0x00,0x00\n\t"  // 0x004332B2: mov edi, dword ptr [esi + 0x7a0]
        ".byte 0x85,0xff\n\t"  // 0x004332B8: test edi, edi
        ".byte 0x74\n\t"  // 0x004332BA: je 0x4332df
        ".byte L_cleanup_004332df_%=-(.+1)\n\t"
        ".byte 0x8b,0xcf\n\t"  // 0x004332BC: mov ecx, edi
        "call " NFS_ASM_CODE(4564016) "\n\t"  // 0x004332BE: call 0x45a430
        ".byte 0x6a,0x00\n\t"  // 0x004332C3: push 0
        ".byte 0x6a,0x14\n\t"  // 0x004332C5: push 0x14
        "call %P[account]\n\t"  // 0x004332C7: call 0x452880
        ".byte 0x8b,0x0d\n\t"  // 0x004332CC: mov ecx, dword ptr [0x8f7ea8]
        ".long " NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) "\n\t"
        ".byte 0x8b,0x01\n\t"  // 0x004332D2: mov eax, dword ptr [ecx]
        ".byte 0x83,0xc4,0x08\n\t"  // 0x004332D4: add esp, 8
        ".byte 0x6a,0x00\n\t"  // 0x004332D7: push 0
        ".byte 0x6a,0x14\n\t"  // 0x004332D9: push 0x14
        ".byte 0x57\n\t"  // 0x004332DB: push edi
        ".byte 0xff,0x50,0x04\n\t"  // 0x004332DC: call dword ptr [eax + 4]
        "L_cleanup_004332df_%=:\n\t"
        ".byte 0x8b,0xbe,0xb0,0x07,0x00,0x00\n\t"  // 0x004332DF: mov edi, dword ptr [esi + 0x7b0]
        ".byte 0x85,0xff\n\t"  // 0x004332E5: test edi, edi
        ".byte 0x74\n\t"  // 0x004332E7: je 0x433302
        ".byte L_cleanup_00433302_%=-(.+1)\n\t"
        ".byte 0x8b,0xcf\n\t"  // 0x004332E9: mov ecx, edi
        "call " NFS_ASM_CODE(4210384) "\n\t"  // 0x004332EB: call 0x403ed0
        ".byte 0x6a,0x00\n\t"  // 0x004332F0: push 0
        ".byte 0x68,0x84,0x00,0x00,0x00\n\t"  // 0x004332F2: push 0x84
        ".byte 0x57\n\t"  // 0x004332F7: push edi
        ".byte 0xb9\n\t"  // 0x004332F8: mov ecx, 0x925b30
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        "call " NFS_ASM_CODE(6095728) "\n\t"  // 0x004332FD: call 0x5d0370
        "L_cleanup_00433302_%=:\n\t"
        ".byte 0xc7,0x45,0x00\n\t"  // 0x00433302: mov dword ptr [ebp], 0x890970
        ".long " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4" "\n\t"
        ".byte 0x8b,0x4d,0x04\n\t"  // 0x00433309: mov ecx, dword ptr [ebp + 4]
        ".byte 0x55\n\t"  // 0x0043330C: push ebp
        ".byte 0xc6,0x44,0x24,0x2c,0x02\n\t"  // 0x0043330D: mov byte ptr [esp + 0x2c], 2
        "call " NFS_ASM_CODE(6117968) "\n\t"  // 0x00433312: call 0x5d5a50
        ".byte 0x8d,0x8e,0x60,0x07,0x00,0x00\n\t"  // 0x00433317: lea ecx, [esi + 0x760]
        ".byte 0xc6,0x44,0x24,0x28,0x01\n\t"  // 0x0043331D: mov byte ptr [esp + 0x28], 1
        "call " NFS_ASM_CODE(4383776) "\n\t"  // 0x00433322: call 0x42e420
        ".byte 0xc7,0x03\n\t"  // 0x00433327: mov dword ptr [ebx], 0x890970
        ".long " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4" "\n\t"
        ".byte 0x8b,0x4b,0x04\n\t"  // 0x0043332D: mov ecx, dword ptr [ebx + 4]
        ".byte 0x53\n\t"  // 0x00433330: push ebx
        ".byte 0xc6,0x44,0x24,0x2c,0x00\n\t"  // 0x00433331: mov byte ptr [esp + 0x2c], 0
        "call " NFS_ASM_CODE(6117968) "\n\t"  // 0x00433336: call 0x5d5a50
        ".byte 0x8b,0xce\n\t"  // 0x0043333B: mov ecx, esi
        ".byte 0xc7,0x44,0x24,0x28,0xff,0xff,0xff,0xff\n\t"  // 0x0043333D: mov dword ptr [esp + 0x28], 0xffffffff
        "call " NFS_ASM_CODE(4399200) "\n\t"  // 0x00433345: call 0x432060
        ".byte 0x8b,0x4c,0x24,0x20\n\t"  // 0x0043334A: mov ecx, dword ptr [esp + 0x20]
        ".byte 0x5f\n\t"  // 0x0043334E: pop edi
        ".byte 0x5e\n\t"  // 0x0043334F: pop esi
        ".byte 0x5d\n\t"  // 0x00433350: pop ebp
        ".byte 0x5b\n\t"  // 0x00433351: pop ebx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"  // 0x00433352: mov dword ptr fs:[0], ecx
        ".byte 0x83,0xc4,0x1c\n\t"  // 0x00433359: add esp, 0x1c
        ".byte 0xc3\n\t"  // 0x0043335C: ret
        NFS_ASM_ENTRY(8816480)
        ".byte 0x8b,0x4d,0xf0\n\t"  // 0x00868760: mov ecx, dword ptr [ebp - 0x10]
        "jmp " NFS_ASM_CODE(4399200) "\n\t"  // 0x00868763: jmp 0x432060
        NFS_ASM_ENTRY(8816488)
        ".byte 0x83,0x7d,0xf0,0x00\n\t"  // 0x00868768: cmp dword ptr [ebp - 0x10], 0
        ".byte 0x0f,0x84\n\t"  // 0x0086876C: je 0x868782
        ".long L_cleanup_00868782_%=-(.+4)\n\t"
        ".byte 0x8b,0x45,0xf0\n\t"  // 0x00868772: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x05,0x58,0x07,0x00,0x00\n\t"  // 0x00868775: add eax, 0x758
        ".byte 0x89,0x45,0xec\n\t"  // 0x0086877A: mov dword ptr [ebp - 0x14], eax
        ".byte 0xe9\n\t"  // 0x0086877D: jmp 0x868789
        ".long L_cleanup_00868789_%=-(.+4)\n\t"
        "L_cleanup_00868782_%=:\n\t"
        ".byte 0xc7,0x45,0xec,0x00,0x00,0x00,0x00\n\t"  // 0x00868782: mov dword ptr [ebp - 0x14], 0
        "L_cleanup_00868789_%=:\n\t"
        ".byte 0x8b,0x4d,0xec\n\t"  // 0x00868789: mov ecx, dword ptr [ebp - 0x14]
        "jmp " NFS_ASM_CODE(4208624) "\n\t"  // 0x0086878C: jmp 0x4037f0
        NFS_ASM_ENTRY(8816529)
        ".byte 0x83,0x7d,0xf0,0x00\n\t"  // 0x00868791: cmp dword ptr [ebp - 0x10], 0
        ".byte 0x0f,0x84\n\t"  // 0x00868795: je 0x8687ab
        ".long L_cleanup_008687ab_%=-(.+4)\n\t"
        ".byte 0x8b,0x45,0xf0\n\t"  // 0x0086879B: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x05,0x60,0x07,0x00,0x00\n\t"  // 0x0086879E: add eax, 0x760
        ".byte 0x89,0x45,0xe8\n\t"  // 0x008687A3: mov dword ptr [ebp - 0x18], eax
        ".byte 0xe9\n\t"  // 0x008687A6: jmp 0x8687b2
        ".long L_cleanup_008687b2_%=-(.+4)\n\t"
        "L_cleanup_008687ab_%=:\n\t"
        ".byte 0xc7,0x45,0xe8,0x00,0x00,0x00,0x00\n\t"  // 0x008687AB: mov dword ptr [ebp - 0x18], 0
        "L_cleanup_008687b2_%=:\n\t"
        ".byte 0x8b,0x4d,0xe8\n\t"  // 0x008687B2: mov ecx, dword ptr [ebp - 0x18]
        "jmp " NFS_ASM_CODE(4383776) "\n\t"  // 0x008687B5: jmp 0x42e420
        NFS_ASM_ENTRY(8816570)
        ".byte 0x83,0x7d,0xf0,0x00\n\t"  // 0x008687BA: cmp dword ptr [ebp - 0x10], 0
        ".byte 0x0f,0x84\n\t"  // 0x008687BE: je 0x8687d4
        ".long L_cleanup_008687d4_%=-(.+4)\n\t"
        ".byte 0x8b,0x45,0xf0\n\t"  // 0x008687C4: mov eax, dword ptr [ebp - 0x10]
        ".byte 0x05,0x6c,0x07,0x00,0x00\n\t"  // 0x008687C7: add eax, 0x76c
        ".byte 0x89,0x45,0xe4\n\t"  // 0x008687CC: mov dword ptr [ebp - 0x1c], eax
        ".byte 0xe9\n\t"  // 0x008687CF: jmp 0x8687db
        ".long L_cleanup_008687db_%=-(.+4)\n\t"
        "L_cleanup_008687d4_%=:\n\t"
        ".byte 0xc7,0x45,0xe4,0x00,0x00,0x00,0x00\n\t"  // 0x008687D4: mov dword ptr [ebp - 0x1c], 0
        "L_cleanup_008687db_%=:\n\t"
        ".byte 0x8b,0x4d,0xe4\n\t"  // 0x008687DB: mov ecx, dword ptr [ebp - 0x1c]
        "jmp " NFS_ASM_CODE(4215376) "\n\t"  // 0x008687DE: jmp 0x405250
        NFS_ASM_ENTRY(8816611)
        ".byte 0xb8\n\t"  // 0x008687E3: mov eax, 0x8c9bc0
        ".long " NFS_ASM_AT(rdata_008C9BC0, +0x0, 0x008c9bc0) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x008687E8: jmp 0x7c4cd0
        ".att_syntax prefix\n\t"
        : : [account] "i" (&::nfs::memory::AttributeAllocation::AdjustAccountedBytes)
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x0043EF00, 109 bytes. Cop manager task hook (vtable 0x008918D8 slot
// 39, on the base at +0x8): the timer +0xA4 loses the time step; when the
// task is the manager's own (+0x78), the manager (self - 8) runs its debug
// update 0x00406500, clears +0xB8, then 0x0042E930, 0x004314C0,
// 0x0043E8D0, 0x00439EE0, 0x0042E8D0 (all thiscall, no stack argument),
// and the timer +0xA8 loses the time step too. Answers 1. Thiscall,
// `ret 0x8`.





}  // namespace nfs::ai

NFS_BIND_CODE(0x004331f0, nfs::ai::Destroy_4331f0);
NFS_DIAGNOSTIC_CODE(0x004331f0, nfs::ai::Destroy_4331f0);
