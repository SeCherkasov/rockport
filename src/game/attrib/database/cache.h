#pragma once

#include "game/attrib/images/image_cache_storage.h"

namespace nfs::attrib {
ChunkImage* ChunkImageCreate(const char* name, void* data, unsigned size);
void NFS_THISCALL BufferOwnerRelease(void* self, unsigned key, void* data, unsigned size);
bool RegisterBuffer(const char* name, void* data, unsigned size);
bool UnregisterBuffer(const char* name);
void UnregisterImage(const char* name);
void FrontendUnload();
}  // namespace nfs::attrib
