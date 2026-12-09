#include "game/sim/interface_list_storage.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "platform/native_frame_unwind.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}  // namespace nfs::stl



namespace nfs::stl {

// 0x005D5A50, ours since sortedmap.cpp, and 0x0041C130, ours since
// vectorerase.cpp: the destructor below reaches both, and both by name.
//
// The element is left incomplete: only its name takes part in the mangling.
struct Pair;
struct PairVector;
void* NFS_THISCALL SortedRemoveValue8(void* self, const void* value);
Pair* NFS_THISCALL EraseRange(PairVector* self, Pair* first, Pair* last);

}  // namespace nfs::stl

namespace nfs::ai {

namespace {

// The vtable the base leaves behind, the same in all twelve.
constexpr auto kBaseVtable = NFS_DATA_LOCATION(sharedUnitAndBaseInterface, 0x4);

// The linear search over the pair vector: three arguments on the stack, and
// the answer is a position in the range even when the key is not there.
using FindFn = void*(const void* first, const void* last, unsigned key);

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using EraseRangeFn = decltype(::nfs::stl::EraseRange);

// 0x0042E420, 0x00643B60, 0x0067E800 and 0x006F6BC0: the destructor that
// answers the constructor above, for four of the twelve.
//
// It undoes the constructor's two acts in the reverse order it did them, and
// one more besides: the object also stands in a vector of pairs at a fixed
// address, and it comes out of that first. The vector is the four words
// array/grow.cpp builds -- the elements at +0x04 and the count at +0x0C -- and
// what is looked for in it is the word the constructor's subobject holds at
// +0x08. The search answers a position whether it found anything or not, and
// the erase of an empty range is a no-op, which is why nothing here guards it.
//
// Then the base's vtable goes back in place and the owner takes the object off
// itself. The owner is where the constructor put it, at +0x04.
template <unsigned Vtable, unsigned Container>
void NFS_THISCALL DestroyBound(void* self) {
    At<unsigned>(self, 0x0) = NFS_DATA(Vtable);

    unsigned char* const first =
        *reinterpret_cast<unsigned char**>(NFS_DATA(Container) + 0x4u);
    const unsigned count = *reinterpret_cast<const unsigned*>(NFS_DATA(Container) + 0xcu);
    unsigned char* const found = reinterpret_cast<unsigned char*>(
        ::nfs::Named<FindFn>(&::nfs::stl::FindPairByKey_5d51f0)(first, first + count * 8u,
                                       At<unsigned>(self, 0x8)));
    CodeAt<EraseRangeFn>(0x0041c130u)(
        reinterpret_cast<::nfs::stl::PairVector*>(NFS_DATA(Container)),
        reinterpret_cast<::nfs::stl::Pair*>(found),
        reinterpret_cast<::nfs::stl::Pair*>(found + 8));

    void* const owner = At<void*>(self, 0x4);
    At<unsigned>(self, 0x0) = NFS_LOCATION_ADDRESS(kBaseVtable);
    ::nfs::stl::SortedRemoveValue8(owner, self);
}

// Only the registered 0x0042E420 instantiation is restored, THIS0 / bare RET.
// Keep the native state-0 owner unlink if Search/Erase raises. Publish the
// derived vptr before reading the id/count/base and retain the raw DWORD range.
// The final owner-list removal remains unconditional, as in the existing body.
template <>
void NFS_THISCALL DestroyBound<0x0089188cu, 0x00934ce0u>(
    [[maybe_unused]] void* self) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0x6a,0xff\n\t"  // 0x0042E420: push -1
        ".byte 0x68\n\t"  // 0x0042E422: push 0x868308
        ".long " NFS_ASM_CODE(8815368) "\n\t"
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"  // 0x0042E427: mov eax, dword ptr fs:[0]
        ".byte 0x50\n\t"  // 0x0042E42D: push eax
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"  // 0x0042E42E: mov dword ptr fs:[0], esp
        ".byte 0x51\n\t"  // 0x0042E435: push ecx
        ".byte 0x56\n\t"  // 0x0042E436: push esi
        ".byte 0x8b,0xf1\n\t"  // 0x0042E437: mov esi, ecx
        ".byte 0x89,0x74,0x24,0x04\n\t"  // 0x0042E439: mov dword ptr [esp + 4], esi
        ".byte 0xc7,0x06\n\t"  // 0x0042E43D: mov dword ptr [esi], 0x89188c
        ".long " NFS_ASM_AT(registeredAiInterfaceTables, +0x6c, 0x0089188c) "\n\t"
        ".byte 0x8b,0x46,0x08\n\t"  // 0x0042E443: mov eax, dword ptr [esi + 8]
        ".byte 0x8b,0x0d\n\t"  // 0x0042E446: mov ecx, dword ptr [0x934cec]
        ".long " NFS_ASM_AT(pursuitCauseIdRegistry, +0x0, 0x00934ce0) "+12" "\n\t"
        ".byte 0x50\n\t"  // 0x0042E44C: push eax
        ".byte 0xa1\n\t"  // 0x0042E44D: mov eax, dword ptr [0x934ce4]
        ".long " NFS_ASM_AT(pursuitCauseIdRegistry, +0x0, 0x00934ce0) "+4" "\n\t"
        ".byte 0x8d,0x14,0xc8\n\t"  // 0x0042E452: lea edx, [eax + ecx*8]
        ".byte 0x52\n\t"  // 0x0042E455: push edx
        ".byte 0x50\n\t"  // 0x0042E456: push eax
        ".byte 0xc7,0x44,0x24,0x1c,0x00,0x00,0x00,0x00\n\t"  // 0x0042E457: mov dword ptr [esp + 0x1c], 0
        ".byte 0xe8\n\t"  // 0x0042E45F: call 0x5d51f0
        ".long " NFS_ASM_CODE(6115824) "-(.+4)" "\n\t"
        ".byte 0x83,0xc4,0x0c\n\t"  // 0x0042E464: add esp, 0xc
        ".byte 0x8d,0x48,0x08\n\t"  // 0x0042E467: lea ecx, [eax + 8]
        ".byte 0x51\n\t"  // 0x0042E46A: push ecx
        ".byte 0x50\n\t"  // 0x0042E46B: push eax
        ".byte 0xb9\n\t"  // 0x0042E46C: mov ecx, 0x934ce0
        ".long " NFS_ASM_AT(pursuitCauseIdRegistry, +0x0, 0x00934ce0) "\n\t"
        ".byte 0xe8\n\t"  // 0x0042E471: call 0x41c130
        ".long " NFS_ASM_CODE(4309296) "-(.+4)" "\n\t"
        ".byte 0x8b,0x4e,0x04\n\t"  // 0x0042E476: mov ecx, dword ptr [esi + 4]
        ".byte 0x56\n\t"  // 0x0042E479: push esi
        ".byte 0xc7,0x44,0x24,0x14,0xff,0xff,0xff,0xff\n\t"  // 0x0042E47A: mov dword ptr [esp + 0x14], 0xffffffff
        ".byte 0xc7,0x06\n\t"  // 0x0042E482: mov dword ptr [esi], 0x890970
        ".long " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4" "\n\t"
        ".byte 0xe8\n\t"  // 0x0042E488: call 0x5d5a50
        ".long " NFS_ASM_CODE(6117968) "-(.+4)" "\n\t"
        ".byte 0x8b,0x4c,0x24,0x08\n\t"  // 0x0042E48D: mov ecx, dword ptr [esp + 8]
        ".byte 0x5e\n\t"  // 0x0042E491: pop esi
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"  // 0x0042E492: mov dword ptr fs:[0], ecx
        ".byte 0x83,0xc4,0x10\n\t"  // 0x0042E499: add esp, 0x10
        ".byte 0xc3\n\t"  // 0x0042E49C: ret
        NFS_ASM_ENTRY(8815360)  // 0x868300
        ".byte 0x8b,0x4d,0xf0\n\t"  // 0x00868300: mov ecx, dword ptr [ebp - 0x10]
        ".byte 0xe9\n\t"  // 0x00868303: jmp 0x401f40
        ".long " NFS_ASM_CODE(4202304) "-(.+4)" "\n\t"
        NFS_ASM_ENTRY(8815368)  // 0x868308
        ".byte 0xb8\n\t"  // 0x00868308: mov eax, 0x8c97fc
        ".long " NFS_ASM_AT(rdata_008C97FC, +0x0, 0x008c97fc) "\n\t"
        ".byte 0xe9\n\t"  // 0x0086830D: jmp 0x7c4cd0
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "-(.+4)" "\n\t"
        ".att_syntax prefix\n\t"
    );
    __builtin_unreachable();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0042e420,
            nfs::ai::DestroyBound<0x0089188cu, 0x00934ce0u>);
NFS_DIAGNOSTIC_CODE(0x0042e420,
            nfs::ai::DestroyBound<0x0089188cu, 0x00934ce0u>);

NFS_BIND_CODE(0x0042e500,
    nfs::memory::DeleteOwnedStorage<0x0042e500, &nfs::ai::DestroyBound<0x0089188cu, 0x00934ce0u>>);
NFS_DIAGNOSTIC_CODE(0x0042e500,
    nfs::memory::DeleteOwnedStorage<0x0042e500, &nfs::ai::DestroyBound<0x0089188cu, 0x00934ce0u>>);
