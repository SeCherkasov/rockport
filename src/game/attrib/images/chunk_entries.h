#pragma once

#include "game/attrib/images/chunk_image.h"

namespace nfs::attrib {

unsigned* NFS_THISCALL Imports(ChunkImage* self, unsigned* count);

bool NFS_THISCALL HasImport(ChunkImage* self, unsigned index);

unsigned NFS_THISCALL ExportCount(ChunkImage* self);
unsigned NFS_THISCALL ExportKey(ChunkImage* self, unsigned index);
void* NFS_THISCALL ExportObject(ChunkImage* self, unsigned index);
unsigned NFS_THISCALL ExportExtra(ChunkImage* self, unsigned index);

unsigned NFS_THISCALL ExportTypeKey(ChunkImage* self, unsigned index);

void NFS_THISCALL SetExport(ChunkImage* self, const unsigned* key, void* object,
                            unsigned extra);

void NFS_THISCALL BindImport(ChunkImage* self, unsigned index, void* data,
                             unsigned size, void* owner);

ChunkImage* NFS_THISCALL Construct(ChunkImage* self, TypeRegistry* types,
                                   unsigned name_key, void* data, unsigned size,
                                   void* owner);

void NFS_THISCALL ApplyFixups(ChunkImage* self);

unsigned NFS_THISCALL HasUnboundImports(ChunkImage* self);
bool NFS_THISCALL NoExportsResolved(ChunkImage* self);

const char* NFS_THISCALL ImportName(ChunkImage* self, unsigned index);

void NFS_THISCALL NotifyUnload(ChunkImage* self);
void NFS_THISCALL Unload(ChunkImage* self);

void NFS_THISCALL Destruct(ChunkImage* self);
void* NFS_THISCALL DeletingDestruct(ChunkImage* self, unsigned flags);

bool NFS_THISCALL ReleaseImage(ChunkImage* self);

void NFS_THISCALL OwnerRelease(void* self, unsigned key, void* data,
                               unsigned size);

}  // namespace nfs::attrib
