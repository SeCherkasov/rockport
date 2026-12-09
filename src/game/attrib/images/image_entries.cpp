#include "game/attrib/images/chunk_entries.h"

#include "core/hook.h"

namespace nfs::attrib {

unsigned* NFS_THISCALL Imports(ChunkImage* self, unsigned* count) {
    return self->GetImports(count);
}

bool NFS_THISCALL HasImport(ChunkImage* self, unsigned index) {
    return self->HasImport(index);
}

unsigned NFS_THISCALL ExportCount(ChunkImage* self) {
    return self->ExportCount();
}

unsigned NFS_THISCALL ExportKey(ChunkImage* self, unsigned index) {
    return self->ExportKey(index);
}

void* NFS_THISCALL ExportObject(ChunkImage* self, unsigned index) {
    return self->ExportObject(index);
}

unsigned NFS_THISCALL ExportExtra(ChunkImage* self, unsigned index) {
    return self->ExportExtra(index);
}

unsigned NFS_THISCALL ExportTypeKey(ChunkImage* self, unsigned index) {
    return self->ExportTypeKey(index);
}

void NFS_THISCALL SetExport(ChunkImage* self, const unsigned* key, void* object,
                            unsigned extra) {
    self->SetExport(key, object, extra);
}

void NFS_THISCALL BindImport(ChunkImage* self, unsigned index, void* data,
                             unsigned size, void* owner) {
    self->BindImport(index, data, size, owner);
}

ChunkImage* NFS_THISCALL Construct(ChunkImage* self, TypeRegistry* types,
                                   unsigned nameKey, void* data, unsigned size,
                                   void* owner) {
    return self->Initialize(types, nameKey, data, size, owner);
}

void NFS_THISCALL ApplyFixups(ChunkImage* self) {
    self->Link();
}

unsigned NFS_THISCALL HasUnboundImports(ChunkImage* self) {
    return self->HasUnboundImports();
}

bool NFS_THISCALL NoExportsResolved(ChunkImage* self) {
    return self->NoExportsResolved();
}

const char* NFS_THISCALL ImportName(ChunkImage* self, unsigned index) {
    return self->ImportName(index);
}

void NFS_THISCALL NotifyUnload(ChunkImage* self) {
    self->NotifyUnload();
}

void NFS_THISCALL Unload(ChunkImage* self) {
    self->Unload();
}

void NFS_THISCALL Destruct(ChunkImage* self) {
    self->Destroy();
}

void* NFS_THISCALL DeletingDestruct(ChunkImage* self, unsigned flags) {
    return self->Delete(flags);
}

bool NFS_THISCALL ReleaseImage(ChunkImage* self) {
    return self->ReleaseReference();
}

void NFS_THISCALL OwnerRelease(void*, unsigned, void* data, unsigned) {
    static_cast<ChunkImage*>(data)->ReleaseReference();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00452710, nfs::attrib::HasUnboundImports);
NFS_DIAGNOSTIC_CODE(0x00452710, nfs::attrib::HasUnboundImports);
NFS_BIND_CODE(0x00452850, nfs::attrib::NoExportsResolved);
NFS_DIAGNOSTIC_CODE(0x00452850, nfs::attrib::NoExportsResolved);
NFS_BIND_CODE(0x004526a0, nfs::attrib::ImportName);
NFS_DIAGNOSTIC_CODE(0x004526a0, nfs::attrib::ImportName);
NFS_BIND_CODE(0x00452680, nfs::attrib::Imports);
NFS_DIAGNOSTIC_CODE(0x00452680, nfs::attrib::Imports);
NFS_BIND_CODE(0x004526c0, nfs::attrib::HasImport);
NFS_DIAGNOSTIC_CODE(0x004526c0, nfs::attrib::HasImport);
NFS_BIND_CODE(0x00452790, nfs::attrib::ExportCount);
NFS_DIAGNOSTIC_CODE(0x00452790, nfs::attrib::ExportCount);
NFS_BIND_CODE(0x004527a0, nfs::attrib::ExportKey);
NFS_DIAGNOSTIC_CODE(0x004527a0, nfs::attrib::ExportKey);
NFS_BIND_CODE(0x00452820, nfs::attrib::ExportObject);
NFS_DIAGNOSTIC_CODE(0x00452820, nfs::attrib::ExportObject);
NFS_BIND_CODE(0x00452830, nfs::attrib::ExportExtra);
NFS_DIAGNOSTIC_CODE(0x00452830, nfs::attrib::ExportExtra);
NFS_BIND_CODE(0x004527b0, nfs::attrib::ExportTypeKey);
NFS_DIAGNOSTIC_CODE(0x004527b0, nfs::attrib::ExportTypeKey);
NFS_BIND_CODE(0x00455f70, nfs::attrib::SetExport);
NFS_DIAGNOSTIC_CODE(0x00455f70, nfs::attrib::SetExport);
NFS_BIND_CODE(0x004526e0, nfs::attrib::BindImport);
NFS_DIAGNOSTIC_CODE(0x004526e0, nfs::attrib::BindImport);
NFS_BIND_CODE(0x00455d70, nfs::attrib::Construct);
NFS_DIAGNOSTIC_CODE(0x00455d70, nfs::attrib::Construct);

NFS_BIND_CODE(0x00452720, nfs::attrib::NotifyUnload);
NFS_DIAGNOSTIC_CODE(0x00452720, nfs::attrib::NotifyUnload);
NFS_BIND_CODE(0x0045c090, nfs::attrib::Unload);
NFS_DIAGNOSTIC_CODE(0x0045c090, nfs::attrib::Unload);
NFS_BIND_CODE(0x0045c380, nfs::attrib::Destruct);
NFS_DIAGNOSTIC_CODE(0x0045c380, nfs::attrib::Destruct);
NFS_BIND_CODE(0x0045c440, nfs::attrib::DeletingDestruct);
NFS_DIAGNOSTIC_CODE(0x0045c440, nfs::attrib::DeletingDestruct);
NFS_BIND_CODE(0x0045c490, nfs::attrib::ReleaseImage);
NFS_DIAGNOSTIC_CODE(0x0045c490, nfs::attrib::ReleaseImage);
NFS_BIND_CODE(0x00659200, nfs::attrib::OwnerRelease);
NFS_DIAGNOSTIC_CODE(0x00659200, nfs::attrib::OwnerRelease);

NFS_BIND_CODE(0x00457670, nfs::attrib::ApplyFixups);
NFS_DIAGNOSTIC_CODE(0x00457670, nfs::attrib::ApplyFixups);
