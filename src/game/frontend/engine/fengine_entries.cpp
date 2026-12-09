#include "game/frontend/engine/fengine.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {

void* NFS_THISCALL FindByNameHash_5b0870(void* self, int hash) {
    return static_cast<FEngine*>(self)->FindLibraryByHash(hash);
}

void* NFS_THISCALL AddIdlePackage_5b74c0(void* self, void* package) {
    return static_cast<FEngine*>(self)->AddIdlePackage(
        static_cast<FEPackage*>(package));
}

void* NFS_THISCALL RemoveIdlePackage_5b7520(void* self, void* package) {
    return static_cast<FEngine*>(self)->RemoveIdlePackage(
        static_cast<FEPackage*>(package));
}

void* NFS_THISCALL FindByName_5b7580(void* self, const char* name) {
    return static_cast<FEngine*>(self)->FindIdlePackage(name);
}

void* NFS_THISCALL AddLibraryPackage_5b75a0(void* self, void* package) {
    return static_cast<FEngine*>(self)->AddLibraryPackage(
        static_cast<FELibraryPackage*>(package));
}

void* NFS_THISCALL RemoveLibraryPackage_5b7600(void* self, void* package) {
    return static_cast<FEngine*>(self)->RemoveLibraryPackage(
        static_cast<FELibraryPackage*>(package));
}

void* NFS_THISCALL FindByName_5b7660(void* self, const char* name) {
    return static_cast<FEngine*>(self)->FindLibraryByName(name);
}

unsigned NFS_THISCALL QueueMessageEntry(
    void* self, void* first, void* second, void* third, void* fourth, void* fifth) {
    return static_cast<FEngine*>(self)->QueueMessage(first, second, third, fourth, fifth);
}

void NFS_THISCALL FEngine_QueuePackageCommand(
    void* self, unsigned tag, unsigned rank, unsigned extra) {
    static_cast<FEngine*>(self)->QueuePackageCommand(tag, rank, extra);
}

void* NFS_THISCALL AppendNode_5b79b0(
    void* self, void* owner, char flagged, unsigned mask) {
    return static_cast<FEngine*>(self)->QueuePackageBits(
        static_cast<FEPackage*>(owner), flagged, mask);
}

void NFS_THISCALL UnloadLibraryPackage_5bb7e0(void* self, void* package) {
    static_cast<FEngine*>(self)->UnloadLibraryPackage(
        static_cast<FELibraryPackage*>(package));
}

unsigned char NFS_THISCALL FEngine_UnloadPackage(void* self, void* package) {
    return static_cast<FEngine*>(self)->UnloadPackage(
        static_cast<FEPackage*>(package));
}

void NFS_THISCALL FEngine_ProcessMessageQueue(void* self) {
    static_cast<FEngine*>(self)->ProcessMessageQueue();
}

void* NFS_THISCALL LoadPackage_5c4d90(void* self, void* image, unsigned word) {
    return static_cast<FEngine*>(self)->LoadPackage(image, word);
}

void* NFS_THISCALL FindOrLoadLeaf_5c4df0(
    void* self, const char* path, unsigned char kind, void* payload) {
    return static_cast<FEngine*>(self)->FindOrLoadLeaf(path, kind, payload);
}

void NFS_THISCALL FEngine_ProcessPackageCommands(void* self) {
    static_cast<FEngine*>(self)->ProcessPackageCommands();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b0870, nfs::frontend::FindByNameHash_5b0870);
NFS_DIAGNOSTIC_CODE(0x005b0870, nfs::frontend::FindByNameHash_5b0870);
NFS_BIND_CODE(0x005b74c0, nfs::frontend::AddIdlePackage_5b74c0);
NFS_DIAGNOSTIC_CODE(0x005b74c0, nfs::frontend::AddIdlePackage_5b74c0);
NFS_BIND_CODE(0x005b7520, nfs::frontend::RemoveIdlePackage_5b7520);
NFS_DIAGNOSTIC_CODE(0x005b7520, nfs::frontend::RemoveIdlePackage_5b7520);
NFS_BIND_CODE(0x005b7580, nfs::frontend::FindByName_5b7580);
NFS_DIAGNOSTIC_CODE(0x005b7580, nfs::frontend::FindByName_5b7580);
NFS_BIND_CODE(0x005b75a0, nfs::frontend::AddLibraryPackage_5b75a0);
NFS_DIAGNOSTIC_CODE(0x005b75a0, nfs::frontend::AddLibraryPackage_5b75a0);
NFS_BIND_CODE(0x005b7600, nfs::frontend::RemoveLibraryPackage_5b7600);
NFS_DIAGNOSTIC_CODE(0x005b7600, nfs::frontend::RemoveLibraryPackage_5b7600);
NFS_BIND_CODE(0x005b7660, nfs::frontend::FindByName_5b7660);
NFS_DIAGNOSTIC_CODE(0x005b7660, nfs::frontend::FindByName_5b7660);
NFS_BIND_CODE(0x005b7780, nfs::frontend::QueueMessageEntry);
NFS_DIAGNOSTIC_CODE(0x005b7780, nfs::frontend::QueueMessageEntry);
NFS_BIND_CODE(0x005b7880, nfs::frontend::FEngine_QueuePackageCommand);
NFS_DIAGNOSTIC_CODE(0x005b7880, nfs::frontend::FEngine_QueuePackageCommand);
NFS_BIND_CODE(0x005b79b0, nfs::frontend::AppendNode_5b79b0);
NFS_DIAGNOSTIC_CODE(0x005b79b0, nfs::frontend::AppendNode_5b79b0);
NFS_BIND_CODE(0x005bb7e0, nfs::frontend::UnloadLibraryPackage_5bb7e0);
NFS_DIAGNOSTIC_CODE(0x005bb7e0, nfs::frontend::UnloadLibraryPackage_5bb7e0);
NFS_BIND_CODE(0x005be6a0, nfs::frontend::FEngine_UnloadPackage);
NFS_DIAGNOSTIC_CODE(0x005be6a0, nfs::frontend::FEngine_UnloadPackage);
NFS_BIND_CODE(0x005c1460, nfs::frontend::FEngine_ProcessMessageQueue);
NFS_DIAGNOSTIC_CODE(0x005c1460, nfs::frontend::FEngine_ProcessMessageQueue);
NFS_BIND_CODE(0x005c4d90, nfs::frontend::LoadPackage_5c4d90);
NFS_DIAGNOSTIC_CODE(0x005c4d90, nfs::frontend::LoadPackage_5c4d90);
NFS_BIND_CODE(0x005c4df0, nfs::frontend::FindOrLoadLeaf_5c4df0);
NFS_DIAGNOSTIC_CODE(0x005c4df0, nfs::frontend::FindOrLoadLeaf_5c4df0);
NFS_BIND_CODE(0x005c4f60, nfs::frontend::FEngine_ProcessPackageCommands);
NFS_DIAGNOSTIC_CODE(0x005c4f60, nfs::frontend::FEngine_ProcessPackageCommands);
