#include "game/anim/resources/symbol_registries.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SymbolRegistryEntries {
    static unsigned Find(AnimationSymbolTables* self, volatile unsigned* words) {
        return self->FindArgument(words[0]);
    }
    static unsigned FindSecond(AnimationSymbolTables* self, volatile unsigned* words) {
        return self->FindSecondArgument(words[0]);
    }
    static char* Add(AnimationSymbolTables* self, const volatile unsigned* words) {
        return self->AddArguments(words);
    }
};
}  // namespace nfs::anim
namespace nfs::shape14 {
__attribute__((naked)) void* NFS_THISCALL AssignTwoParts(void*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $12"
                 :: "i"(&anim::SymbolRegistryEntries::Add));
}
}  // namespace nfs::shape14
namespace nfs::shape27 {
__attribute__((naked)) void* NFS_THISCALL FindIfFlagged(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&anim::SymbolRegistryEntries::FindSecond));
}
}  // namespace nfs::shape27
namespace nfs::audio {
void NFS_THISCALL Remove_4a1ed0(void* self, const char* name) {
    static_cast<anim::AnimationSymbolTables*>(self)->Remove(name);
}
void NFS_THISCALL Remove_4a1f60(void* self, const char* name) {
    static_cast<anim::AnimationSymbolTables*>(self)->Remove(name);
}
__attribute__((naked)) unsigned NFS_THISCALL Find_4a1f20(void*, const char*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&anim::SymbolRegistryEntries::Find));
}
__attribute__((naked)) unsigned NFS_THISCALL Find_4a1fb0(void*, const char*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&anim::SymbolRegistryEntries::Find));
}
void NFS_THISCALL Clear_4a1ff0(void* self) { static_cast<anim::AnimationSymbolTables*>(self)->Clear(); }
void NFS_THISCALL Clear_4a2010(void* self) { static_cast<anim::AnimationSymbolTables*>(self)->Clear(); }
}  // namespace nfs::audio
namespace nfs::shape5 {
// Preserve the names used by the existing registration metadata.
template <unsigned BaseAddress, unsigned Target>
unsigned CallOnFixedObject(void* first, void* second) {
    static_assert(BaseAddress == 0x91182cu);
    if constexpr (Target == 0x492290u) {
        return reinterpret_cast<unsigned>(anim::AnimationSymbols::Add(
            static_cast<const char*>(first), reinterpret_cast<unsigned>(second)));
    } else {
        static_assert(Target == 0x492440u);
        return anim::AnimationSymbols::Find(static_cast<const char*>(first),
                                            static_cast<unsigned char*>(second));
    }
}
}  // namespace nfs::shape5
NFS_BIND_CODE(0x004a1ed0, nfs::audio::Remove_4a1ed0);
NFS_DIAGNOSTIC_CODE(0x004a1ed0, nfs::audio::Remove_4a1ed0);
NFS_BIND_CODE(0x004a1f20, nfs::audio::Find_4a1f20);
NFS_DIAGNOSTIC_CODE(0x004a1f20, nfs::audio::Find_4a1f20);
NFS_BIND_CODE(0x004a1f60, nfs::audio::Remove_4a1f60);
NFS_DIAGNOSTIC_CODE(0x004a1f60, nfs::audio::Remove_4a1f60);
NFS_BIND_CODE(0x004a1fb0, nfs::audio::Find_4a1fb0);
NFS_DIAGNOSTIC_CODE(0x004a1fb0, nfs::audio::Find_4a1fb0);
NFS_BIND_CODE(0x004a1ff0, nfs::audio::Clear_4a1ff0);
NFS_DIAGNOSTIC_CODE(0x004a1ff0, nfs::audio::Clear_4a1ff0);
NFS_BIND_CODE(0x004a2010, nfs::audio::Clear_4a2010);
NFS_DIAGNOSTIC_CODE(0x004a2010, nfs::audio::Clear_4a2010);
NFS_BIND_CODE(0x004a1ef0, nfs::shape14::AssignTwoParts);
NFS_DIAGNOSTIC_CODE(0x004a1ef0, nfs::shape14::AssignTwoParts);
NFS_BIND_CODE(0x004a1f80, nfs::shape14::AssignTwoParts);
NFS_DIAGNOSTIC_CODE(0x004a1f80, nfs::shape14::AssignTwoParts);
NFS_BIND_CODE(0x004a1f40, nfs::shape27::FindIfFlagged);
NFS_DIAGNOSTIC_CODE(0x004a1f40, nfs::shape27::FindIfFlagged);
NFS_BIND_CODE(0x004a1fd0, nfs::shape27::FindIfFlagged);
NFS_DIAGNOSTIC_CODE(0x004a1fd0, nfs::shape27::FindIfFlagged);
NFS_BIND_CODE(0x004a2810, nfs::shape5::CallOnFixedObject<0x91182cu, 0x492290u>);
NFS_DIAGNOSTIC_CODE(0x004a2810, nfs::shape5::CallOnFixedObject<0x91182cu, 0x492290u>);
NFS_BIND_CODE(0x004a2840, nfs::shape5::CallOnFixedObject<0x91182cu, 0x492440u>);
NFS_DIAGNOSTIC_CODE(0x004a2840, nfs::shape5::CallOnFixedObject<0x91182cu, 0x492440u>);
