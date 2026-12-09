#include "game/memory/pools/fast_memory.h"
#include "game/race/status/race_publication.h"
#include "game/sim/object.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/legacy/class_008a98d0.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "platform/debug_break.h"
#include "platform/native_frame_unwind.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL PublishRatio_66a200(void* self);
}  // namespace nfs::attrib
namespace nfs::car {
void NFS_THISCALL VisitAll_67b390(void* self, void* argument);
}  // namespace nfs::car
namespace nfs::message {
unsigned* RBComplexParams_TypeName(unsigned* out);
}  // namespace nfs::message
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::sim {
}  // namespace nfs::sim



// Apply, Construct, Create, Destroy and others, zPhysics.obj.

namespace nfs::car {

namespace {

// The twenty-four byte element 0x0067B110 moves by value.
struct Element67b110 {
    unsigned words[6];
};

}  // namespace

// 0x0067B110, 121 bytes. make_heap with a predicate over 24-byte elements:
// count is (last - first) / 24 (`imul 0x2AAAAAAB; sar 2`), and for every
// index from count/2 - 1 down to 0 the adjust-heap 0x00676AC0 (cdecl,
// bare `ret`, `add esp,0x28` at the call) gets (first, index, count, copy
// of first[index], pred). The two trailing arguments the one caller pushes
// (0x00681020) are not read. Cdecl, bare `ret`.
using Adjust67b110Fn = void(Element67b110* first, int hole, int count,
                            Element67b110 value, void* pred);

void MakeHeap_67b110(Element67b110* first, Element67b110* last,
                     void* pred) {
    const int count = static_cast<int>(last - first);
    int hole = count / 2;
    while (hole > 0) {
        --hole;
        ::nfs::CodeAt<Adjust67b110Fn>(0x00676ac0u)(first, hole, count,
                                                   first[hole], pred);
    }
}
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0067B6F0, 105 bytes. Message handler on the sub-object at +0x08: when
// the id equals +0x104, the outer object runs 0x00670A30 and 0x0066A170 with
// the payload (both `ret 0x4`) and 0x0066A200 (bare `ret`) and answers 1;
// when it equals +0x74, and byte +0x40 is clear, slot +0x0C of the outer
// object and 0x0067B390 on +0x94 (`ret 0x4`) get the payload, and the answer
// is 1 whatever the byte; otherwise 0. Thiscall, `ret 0x8`.
using Handle67b6f0Fn = void NFS_THISCALL(void* self, void* payload);
using Plain67b6f0Fn = void NFS_THISCALL(void* self);

bool NFS_THISCALL Handle_67b6f0(void* self, unsigned id, void* payload) {
    unsigned char* const outer = static_cast<unsigned char*>(self) - 8;
    if (id == At<unsigned>(self, 0x104)) {
        ::nfs::CodeAt<Handle67b6f0Fn>(0x00670a30u)(outer, payload);
        ::nfs::CodeAt<Handle67b6f0Fn>(0x0066a170u)(outer, payload);
        ::nfs::Named<Plain67b6f0Fn>(&::nfs::attrib::PublishRatio_66a200)(outer);
        return true;
    }
    if (id != At<unsigned>(self, 0x74)) {
        return false;
    }
    if (At<unsigned char>(self, 0x40) == 0) {
        Slot<Handle67b6f0Fn>(outer, 0x0c)(outer, payload);
        ::nfs::Named<Handle67b6f0Fn>(&::nfs::car::VisitAll_67b390)(
            static_cast<unsigned char*>(self) + 0x94, payload);
    }
    return true;
}
// 0x0067B760, 108 bytes. Detach notification: the tracked object at +0xC4
// matches when the argument is null and the slot is empty, or when both are
// set and their words at +0x04 are equal (`sete` on 0x0067B77F). On a match
// the slot is cleared and, unless byte +0x08 is set, slot +0x08 of the
// object at -0x14 runs. Either way every listener in the ring at +0x60
// (next at +0, target at +8, head re-read each step) gets slot +0x14 with
// the argument. Thiscall, `ret 0x4`.
using Notify67b760Fn = void NFS_THISCALL(void* self, void* what);
using Plain67b760Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Detach_67b760(void* self, void* what) {
    void* const tracked = At<void*>(self, 0xc4);
    const bool match = what != nullptr
                           ? tracked != nullptr &&
                                 At<unsigned>(what, 4) ==
                                     At<unsigned>(tracked, 4)
                           : tracked == nullptr;
    if (match) {
        const unsigned char quiet = At<unsigned char>(self, 0x08);
        At<void*>(self, 0xc4) = nullptr;
        if (quiet == 0) {
            void* const outer = static_cast<unsigned char*>(self) - 0x14;
            Slot<Plain67b760Fn>(outer, 0x08)(outer);
        }
    }
    void* node = *static_cast<void**>(At<void*>(self, 0x60));
    while (node != At<void*>(self, 0x60)) {
        void* const target = At<void*>(node, 8);
        Slot<Notify67b760Fn>(target, 0x14)(target, what);
        node = *static_cast<void**>(node);
    }
}
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0067B7D0, 179 bytes. Constructor: the RigidBody base (0x006B59F0,
// `ret 0x8`) with both arguments, eight vtable words at +0x00..+0x68, the
// stream at +0x130 opened on +0x34 (0x00674C40, `ret 0x8`, answers a
// handle) and adopting that handle (0x00674D20, `ret 0x4`), +0x144 cleared
// and the instance counter at 0x0092616C bumped. Answers this. Thiscall,
// `ret 0x8`.
using Base67b7d0Fn = void NFS_THISCALL(void* self, void* a, void* b);
using Open67b7d0Fn = void* NFS_THISCALL(void* self, void* source,
                                        void* extra);
using Adopt67b7d0Fn = void NFS_THISCALL(void* self, void* handle);

void* NFS_THISCALL Construct_67b7d0(void* self, void* a, void* b) {
    auto* const obj = static_cast<Class_008A98D0*>(self);
    ::nfs::CodeAt<Base67b7d0Fn>(0x006b59f0u)(self, a, b);
    void* const stream = static_cast<unsigned char*>(self) + 0x130;
    void* const source = At<void*>(self, 0x34);
    obj->field_0 = NFS_AT(rdata_008A98D0);
    obj->field_8 = NFS_AT(rdata_008A9770, 0x154);
    obj->field_48 = NFS_AT(rdata_008A9770, 0xa8);
    obj->field_50 = NFS_AT(rdata_008A9770);
    obj->field_58 = NFS_AT(rdata_008A9504, 0x264);
    obj->field_60 = NFS_AT(rdata_008A9504, 0x22c);
    obj->field_64 = NFS_AT(rdata_008A9504, 0x228);
    obj->field_68 = NFS_AT(rdata_008A9504, 0x218);
    void* const handle =
        ::nfs::CodeAt<Open67b7d0Fn>(0x00674c40u)(stream, source, nullptr);
    ::nfs::CodeAt<Adopt67b7d0Fn>(0x00674d20u)(stream, handle);
    At<unsigned>(self, 0x144) = 0;
    ++Global<uint32_t>(::nfs::car::kSmackableInstanceCount.Address());
    return self;
}
namespace {

// The 0x38-byte block 0x0067F600 copies out of the parameters and hands to
// the constructor 0x0067B7D0; the word at +0x0C and the three bytes after
// +0x2C are not copied by the original.
struct Block67f600 {
    unsigned words[0x0e];
};

}  // namespace

// 0x0067F600, 245 bytes. Factory: the parameter handle's block must carry
// the RBComplexParams kind 0xA6B47FAC and the name TypeName (0x00668650,
// cdecl) writes, else the block is taken as null -- after a trap
// (0x0045CD20) when only the name differs -- and its +0x08 read faults as in
// the original. The 0x38 bytes at block[+8] are copied, 0x148 bytes come
// from gFastMem (0x005D29D0 on 0x00925B30, `ret 0x8`) and are constructed by
// 0x0067B7D0 (`ret 0x8`) with the handle and the copy; answers the object or
// null. Cdecl, bare `ret`.
using TypeName67f600Fn = unsigned*(unsigned* out);
using Trap67f600Fn = void();
using Alloc67f600Fn = void* NFS_THISCALL(void* pool, unsigned size,
                                         const char* name);
using Build67f600Fn = void* NFS_THISCALL(void* self, void* handle,
                                         Block67f600* block);

void* Create_67f600([[maybe_unused]] void** handle) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x0067F600: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x0067F606: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x0067F608: push 0x87b1b2
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8892850) "\n\t"
        // 0x0067F60D: push eax
        ".byte 0x50\n\t"
        // 0x0067F60E: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x0067F615: sub esp, 0x38
        ".byte 0x83,0xec,0x38\n\t"
        // 0x0067F618: push esi
        ".byte 0x56\n\t"
        // 0x0067F619: push edi
        ".byte 0x57\n\t"
        // 0x0067F61A: mov edi, dword ptr [esp + 0x50]
        ".byte 0x8b,0x7c,0x24,0x50\n\t"
        // 0x0067F61E: mov esi, dword ptr [edi]
        ".byte 0x8b,0x37\n\t"
        // 0x0067F620: lea eax, [esp + 0x50]
        ".byte 0x8d,0x44,0x24,0x50\n\t"
        // 0x0067F624: push eax
        ".byte 0x50\n\t"
        // 0x0067F625: call 0x668650
        "call " NFS_ASM_CODE(6719056) "\n\t"
        // 0x0067F62A: mov eax, dword ptr [esi + 4]
        ".byte 0x8b,0x46,0x04\n\t"
        // 0x0067F62D: add esp, 4
        ".byte 0x83,0xc4,0x04\n\t"
        // 0x0067F630: cmp eax, 0xa6b47fac
        ".byte 0x3d,0xac,0x7f,0xb4,0xa6\n\t"
        // 0x0067F635: jne 0x67f644
        "jne L_factory_0067f600_0067f644_%=\n\t"
        // 0x0067F637: mov eax, dword ptr [esi]
        ".byte 0x8b,0x06\n\t"
        // 0x0067F639: cmp eax, dword ptr [esp + 0x50]
        ".byte 0x3b,0x44,0x24,0x50\n\t"
        // 0x0067F63D: je 0x67f646
        "je L_factory_0067f600_0067f646_%=\n\t"
        // 0x0067F63F: call 0x45cd20
        NFS_ASM_BREAK_INTO_DEBUGGER
        "L_factory_0067f600_0067f644_%=:\n\t"
        // 0x0067F644: xor esi, esi
        ".byte 0x33,0xf6\n\t"
        "L_factory_0067f600_0067f646_%=:\n\t"
        // 0x0067F646: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x46,0x08\n\t"
        // 0x0067F649: mov ecx, dword ptr [eax]
        ".byte 0x8b,0x08\n\t"
        // 0x0067F64B: mov dword ptr [esp + 8], ecx
        ".byte 0x89,0x4c,0x24,0x08\n\t"
        // 0x0067F64F: mov edx, dword ptr [eax + 4]
        ".byte 0x8b,0x50,0x04\n\t"
        // 0x0067F652: mov dword ptr [esp + 0xc], edx
        ".byte 0x89,0x54,0x24,0x0c\n\t"
        // 0x0067F656: mov ecx, dword ptr [eax + 8]
        ".byte 0x8b,0x48,0x08\n\t"
        // 0x0067F659: mov dword ptr [esp + 0x10], ecx
        ".byte 0x89,0x4c,0x24,0x10\n\t"
        // 0x0067F65D: mov edx, dword ptr [eax + 0x10]
        ".byte 0x8b,0x50,0x10\n\t"
        // 0x0067F660: mov dword ptr [esp + 0x18], edx
        ".byte 0x89,0x54,0x24,0x18\n\t"
        // 0x0067F664: mov ecx, dword ptr [eax + 0x14]
        ".byte 0x8b,0x48,0x14\n\t"
        // 0x0067F667: mov dword ptr [esp + 0x1c], ecx
        ".byte 0x89,0x4c,0x24,0x1c\n\t"
        // 0x0067F66B: mov edx, dword ptr [eax + 0x18]
        ".byte 0x8b,0x50,0x18\n\t"
        // 0x0067F66E: mov dword ptr [esp + 0x20], edx
        ".byte 0x89,0x54,0x24,0x20\n\t"
        // 0x0067F672: mov ecx, dword ptr [eax + 0x1c]
        ".byte 0x8b,0x48,0x1c\n\t"
        // 0x0067F675: mov dword ptr [esp + 0x24], ecx
        ".byte 0x89,0x4c,0x24,0x24\n\t"
        // 0x0067F679: mov edx, dword ptr [eax + 0x20]
        ".byte 0x8b,0x50,0x20\n\t"
        // 0x0067F67C: mov dword ptr [esp + 0x28], edx
        ".byte 0x89,0x54,0x24,0x28\n\t"
        // 0x0067F680: mov ecx, dword ptr [eax + 0x24]
        ".byte 0x8b,0x48,0x24\n\t"
        // 0x0067F683: mov dword ptr [esp + 0x2c], ecx
        ".byte 0x89,0x4c,0x24,0x2c\n\t"
        // 0x0067F687: mov edx, dword ptr [eax + 0x28]
        ".byte 0x8b,0x50,0x28\n\t"
        // 0x0067F68A: mov dword ptr [esp + 0x30], edx
        ".byte 0x89,0x54,0x24,0x30\n\t"
        // 0x0067F68E: mov cl, byte ptr [eax + 0x2c]
        ".byte 0x8a,0x48,0x2c\n\t"
        // 0x0067F691: mov byte ptr [esp + 0x34], cl
        ".byte 0x88,0x4c,0x24,0x34\n\t"
        // 0x0067F695: mov edx, dword ptr [eax + 0x30]
        ".byte 0x8b,0x50,0x30\n\t"
        // 0x0067F698: mov dword ptr [esp + 0x38], edx
        ".byte 0x89,0x54,0x24,0x38\n\t"
        // 0x0067F69C: mov eax, dword ptr [eax + 0x34]
        ".byte 0x8b,0x40,0x34\n\t"
        // 0x0067F69F: push 0
        ".byte 0x6a,0x00\n\t"
        // 0x0067F6A1: push 0x148
        ".byte 0x68,0x48,0x01,0x00,0x00\n\t"
        // 0x0067F6A6: mov ecx, 0x925b30
        ".byte 0xb9\n\t"
        ".long " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        // 0x0067F6AB: mov dword ptr [esp + 0x44], eax
        ".byte 0x89,0x44,0x24,0x44\n\t"
        // 0x0067F6AF: call 0x5d29d0
        "call " NFS_ASM_CODE(6105552) "\n\t"
        // 0x0067F6B4: mov dword ptr [esp + 0x50], eax
        ".byte 0x89,0x44,0x24,0x50\n\t"
        // 0x0067F6B8: test eax, eax
        ".byte 0x85,0xc0\n\t"
        // 0x0067F6BA: mov dword ptr [esp + 0x48], 0
        ".byte 0xc7,0x44,0x24,0x48,0x00,0x00,0x00,0x00\n\t"
        // 0x0067F6C2: je 0x67f6e2
        "je L_factory_0067f600_0067f6e2_%=\n\t"
        // 0x0067F6C4: lea ecx, [esp + 8]
        ".byte 0x8d,0x4c,0x24,0x08\n\t"
        // 0x0067F6C8: push ecx
        ".byte 0x51\n\t"
        // 0x0067F6C9: push edi
        ".byte 0x57\n\t"
        // 0x0067F6CA: mov ecx, eax
        ".byte 0x8b,0xc8\n\t"
        // 0x0067F6CC: call 0x67b7d0
        "call " NFS_ASM_CODE(6797264) "\n\t"
        // 0x0067F6D1: pop edi
        ".byte 0x5f\n\t"
        // 0x0067F6D2: pop esi
        ".byte 0x5e\n\t"
        // 0x0067F6D3: mov ecx, dword ptr [esp + 0x38]
        ".byte 0x8b,0x4c,0x24,0x38\n\t"
        // 0x0067F6D7: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x0067F6DE: add esp, 0x44
        ".byte 0x83,0xc4,0x44\n\t"
        // 0x0067F6E1: ret
        ".byte 0xc3\n\t"
        "L_factory_0067f600_0067f6e2_%=:\n\t"
        // 0x0067F6E2: mov ecx, dword ptr [esp + 0x40]
        ".byte 0x8b,0x4c,0x24,0x40\n\t"
        // 0x0067F6E6: pop edi
        ".byte 0x5f\n\t"
        // 0x0067F6E7: xor eax, eax
        ".byte 0x33,0xc0\n\t"
        // 0x0067F6E9: pop esi
        ".byte 0x5e\n\t"
        // 0x0067F6EA: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x0067F6F1: add esp, 0x44
        ".byte 0x83,0xc4,0x44\n\t"
        // 0x0067F6F4: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8892832)  // Original action: parent EBP, allocation at [EBP-0x10].
        // 0x0087B1A0: push 0x148
        ".byte 0x68,0x48,0x01,0x00,0x00\n\t"
        // 0x0087B1A5: mov eax, dword ptr [ebp + 4]
        ".byte 0x8b,0x45,0x04\n\t"
        // 0x0087B1A8: push eax
        ".byte 0x50\n\t"
        // 0x0087B1A9: call 0x6681b0
        "call " NFS_ASM_CODE(6717872) "\n\t"
        // 0x0087B1AE: add esp, 8
        ".byte 0x83,0xc4,0x08\n\t"
        // 0x0087B1B1: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8892850)  // Original handler: publish FuncInfo in EAX for 0x007C4CD0.
        // 0x0087B1B2: mov eax, 0x8de774
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008DE774, +0x0, 0x008de774) "\n\t"
        // 0x0087B1B7: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        : [breakpoint] "i"(&::nfs::platform::BreakIntoDebugger)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
using Delete67bf80Fn = void NFS_THISCALL(void* self, unsigned flags);
namespace {

// 0x005D0370 FastMem_Free -- thiscall on the pool, `ret 0xc`.

// std::list::clear over 12-byte nodes from gFastMem, as the original writes
// it twice at 0x006827A3 and 0x006827CF: the ring is closed on the head
// (re-read from +0x04 for each store), the size at +0x08 zeroed, and every
// former node freed while the next one differs from the head.
void ClearList_682760(void* list) {
    unsigned char* const head = At<unsigned char*>(list, 4);
    unsigned char* node = At<unsigned char*>(head, 0);
    At<void*>(head, 0) = head;
    unsigned char* const again = At<unsigned char*>(list, 4);
    At<void*>(again, 4) = again;
    At<unsigned>(list, 8) = 0;
    while (node != At<unsigned char*>(list, 4)) {
        unsigned char* const next = At<unsigned char*>(node, 0);
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, node, 0xcu, nullptr);
        node = next;
    }
}

}  // namespace

// 0x00682760, 210 bytes. Destructor of an owning list: every node's object
// at +0x08 is deleted through slot +0x00 with 1, the list is cleared twice
// (the owner's clear and the list's own destructor), and the head node goes
// back to gFastMem (0x005D0370 on 0x00925B30, 12 bytes) before +0x04 is
// zeroed. Thiscall, bare `ret`.
void NFS_THISCALL Destroy_682760(void* self) {
    unsigned char* const head = At<unsigned char*>(self, 4);
    for (unsigned char* node = At<unsigned char*>(head, 0); node != head;
         node = At<unsigned char*>(node, 0)) {
        if (void* const object = At<void*>(node, 8)) {
            Slot<Delete67bf80Fn>(object, 0)(object, 1);
        }
    }
    ClearList_682760(self);
    ClearList_682760(self);
    if (void* const last = At<void*>(self, 4)) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, last, 0xcu, nullptr);
    }
    At<void*>(self, 4) = nullptr;
}
using Time67bf80Fn = float();

// 0x006828D0, 241 bytes. Applies a published slot snapshot to the entries:
// the record for id (short +0x08) comes from 0x006721C0 on 0x009261C0
// (`ret 0x4`). Unless the manager at 0x0091E000 has byte +0x198A set, a
// record whose stamp plus 0x008A9330 (rounded to float by `fstp` on
// 0x0068290C) is strictly behind the sim time (0x006E8DE0; `test ah,0x41;
// jne` sends equal and unordered on) has its 0x40 mask words cleared and is
// dropped. A dropped or missing record, or one whose mask is all zero, makes
// GManager::RestorePursuitBreakerIcons (0x005E48F0, `ret 0x4`) run on the
// object held at 0x0091E00C with the id. Then every entry i below short
// +0x0C (0x40 bytes from +0x10) is refreshed (0x00681620, `ret 0x8`) with the
// argument and bit i of the record's mask (zero without a record or from
// 0x800 up). Thiscall, `ret 0x4`.
using Record6828d0Fn = unsigned char* NFS_THISCALL(void* table, int id);
using Refresh6828d0Fn = void NFS_THISCALL(void* entry, unsigned mask,
                                          unsigned bit);

void NFS_THISCALL Apply_6828d0(void* self, unsigned mask) {
    unsigned char* record = ::nfs::CodeAt<Record6828d0Fn>(0x006721c0u)(
        reinterpret_cast<void*>(NFS_AT(bss_009261C0)), At<short>(self, 0x08));
    bool restore = true;
    unsigned char* const manager = Global<unsigned char*>(::nfs::race::PublishedRaceStatus::Address());
    bool scan = manager != nullptr && At<unsigned char>(manager, 0x198a) != 0;
    if (!scan && record != nullptr) {
        volatile float limit =
            At<float>(record, 0) + NFS_OBJ(rdata_008A9330, .field_00);
        const float now = ::nfs::sim::SimulationClock::ElapsedSeconds();
        if (now > limit) {
            ::nfs::FillWords(record + 8, 0u, 0x40u);
            record = nullptr;
        } else {
            scan = true;
        }
    }
    if (scan && record != nullptr) {
        for (unsigned i = 0; i < 0x40u; ++i) {
            if (At<unsigned>(record, 8 + i * 4) != 0) {
                restore = false;
                break;
            }
        }
    }
    if (restore) {
        ::nfs::attrib::GameplayManager::Current()->RestorePursuitBreakerIcons(At<short>(self, 0x08));
    }
    unsigned char* entry = static_cast<unsigned char*>(self) + 0x10;
    for (unsigned i = 0; static_cast<int>(i) < At<short>(self, 0x0c);
         ++i, entry += 0x40) {
        unsigned bit = 0;
        if (record != nullptr && i < 0x800u &&
            ((At<unsigned>(record, 8 + (i >> 5) * 4) >> (i & 0x1f)) & 1u)) {
            bit = 1;
        }
        ::nfs::CodeAt<Refresh6828d0Fn>(0x00681620u)(entry, mask, bit);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067b110, nfs::car::MakeHeap_67b110);
NFS_DIAGNOSTIC_CODE(0x0067b110, nfs::car::MakeHeap_67b110);
NFS_BIND_CODE(0x0067b6f0, nfs::car::Handle_67b6f0);
NFS_DIAGNOSTIC_CODE(0x0067b6f0, nfs::car::Handle_67b6f0);
NFS_BIND_CODE(0x0067b760, nfs::car::Detach_67b760);
NFS_DIAGNOSTIC_CODE(0x0067b760, nfs::car::Detach_67b760);
NFS_BIND_CODE(0x0067b7d0, nfs::car::Construct_67b7d0);
NFS_DIAGNOSTIC_CODE(0x0067b7d0, nfs::car::Construct_67b7d0);
NFS_BIND_CODE(0x0067f600, nfs::car::Create_67f600);
NFS_DIAGNOSTIC_CODE(0x0067f600, nfs::car::Create_67f600);
NFS_BIND_CODE(0x00682760, nfs::car::Destroy_682760);
NFS_DIAGNOSTIC_CODE(0x00682760, nfs::car::Destroy_682760);
NFS_BIND_CODE(0x006828d0, nfs::car::Apply_6828d0);
NFS_DIAGNOSTIC_CODE(0x006828d0, nfs::car::Apply_6828d0);
