#include "game/race/objects/gameplay_object.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"

namespace nfs::race {
bool NFS_THISCALL GetPosition_5e2970(void* self, unsigned* output) {
    return static_cast<GameplayObject*>(self)->ReadPosition(output);
}
bool NFS_THISCALL GetDirection_5dacf0(void* self, unsigned* output) {
    return static_cast<GameplayObject*>(self)->ReadDirection(output);
}
void* NFS_THISCALL Register_5e8130(void* self, const unsigned* description, unsigned kind) {
    return static_cast<GameplayObject*>(self)->Initialize(description, kind);
}
namespace {

GameplayObject* __attribute__((noipa, force_align_arg_pointer)) DeleteStorage(
    GameplayObject* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(GameplayObject), nullptr);
    }
    return self;
}

}  // namespace

// Keep the incoming flags byte live until destruction returns.
GameplayObject* NFS_THISCALL GameplayObject::Delete(GameplayObject*, unsigned) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        :: "i"(&DeleteStorage) : "memory");
}

void NFS_THISCALL Destroy_5e2770(void* self) { static_cast<GameplayObject*>(self)->Destroy(); }
void* FindMarkerByCollection(unsigned key) { return GameplayObjectRegistry::FindMarker(key); }
void* FindActivityByCollection(unsigned key) { return GameplayObjectRegistry::FindActivity(key); }
void* FindCharacterByCollection(unsigned key) { return GameplayObjectRegistry::FindCharacter(key); }
void* FindRouteByCollection(unsigned key) { return GameplayObjectRegistry::FindRoute(key); }
}
namespace nfs::attrib {
void NFS_THISCALL PropagateStreamUse_5e87f0(void*, unsigned char mark, void* record) {
    static_cast<race::GameplayObject*>(record)->MarkStreamUse(mark);
}
void* NFS_THISCALL ConstructRuntimeInstance_5e8210(void* self, CollectionHandle* source,
                                               unsigned kind) {
    return static_cast<race::GameplayObject*>(self)->InitializeCopy(source, kind);
}
}
namespace nfs::dead {
void NFS_THISCALL LinkIntoKindRing(void* self, unsigned kind) {
    static_cast<race::GameplayObject*>(self)->Link(kind);
}
}
namespace nfs::sweep27 {
void NFS_THISCALL UnlinkNode_5dac10(void* self) {
    static_cast<race::GameplayObject*>(self)->Unlink();
}
}

NFS_BIND_CODE(0x005e8130, nfs::race::Register_5e8130);
NFS_DIAGNOSTIC_CODE(0x005e8130, nfs::race::Register_5e8130);
NFS_BIND_CODE(0x005e8210, nfs::attrib::ConstructRuntimeInstance_5e8210);
NFS_DIAGNOSTIC_CODE(0x005e8210, nfs::attrib::ConstructRuntimeInstance_5e8210);
NFS_BIND_CODE(0x005e87f0, nfs::attrib::PropagateStreamUse_5e87f0);
NFS_DIAGNOSTIC_CODE(0x005e87f0, nfs::attrib::PropagateStreamUse_5e87f0);
NFS_BIND_CODE(0x005e2770, nfs::race::Destroy_5e2770);
NFS_DIAGNOSTIC_CODE(0x005e2770, nfs::race::Destroy_5e2770);
NFS_BIND_CODE(0x005dabd0, nfs::dead::LinkIntoKindRing);
NFS_DIAGNOSTIC_CODE(0x005dabd0, nfs::dead::LinkIntoKindRing);
NFS_BIND_CODE(0x005dac10, nfs::sweep27::UnlinkNode_5dac10);
NFS_DIAGNOSTIC_CODE(0x005dac10, nfs::sweep27::UnlinkNode_5dac10);
NFS_BIND_CODE(0x005e1740, nfs::race::FindMarkerByCollection);
NFS_DIAGNOSTIC_CODE(0x005e1740, nfs::race::FindMarkerByCollection);
NFS_BIND_CODE(0x005e1820, nfs::race::FindActivityByCollection);
NFS_DIAGNOSTIC_CODE(0x005e1820, nfs::race::FindActivityByCollection);
NFS_BIND_CODE(0x005e1880, nfs::race::FindCharacterByCollection);
NFS_DIAGNOSTIC_CODE(0x005e1880, nfs::race::FindCharacterByCollection);
NFS_BIND_CODE(0x005e18c0, nfs::race::FindRouteByCollection);
NFS_DIAGNOSTIC_CODE(0x005e18c0, nfs::race::FindRouteByCollection);
NFS_BIND_CODE(0x005e2970, nfs::race::GetPosition_5e2970);
NFS_DIAGNOSTIC_CODE(0x005e2970, nfs::race::GetPosition_5e2970);
NFS_BIND_CODE(0x005dacf0, nfs::race::GetDirection_5dacf0);
NFS_DIAGNOSTIC_CODE(0x005dacf0, nfs::race::GetDirection_5dacf0);
NFS_BIND_CODE(0x005e81e0, nfs::race::GameplayObject::Delete);
NFS_DIAGNOSTIC_CODE(0x005e81e0, nfs::race::GameplayObject::Delete);
