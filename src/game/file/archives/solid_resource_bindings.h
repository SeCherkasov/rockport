#pragma once

#include "core/original.h"

namespace nfs::file {

// The solid owns two borrowed key/value tables in its package image: texture
// handles and secondary resources. Callbacks may replace their storage/counts.
class SolidResourceBindings final {
public:
    static int NFS_THISCALL ReplaceTextureKey(void* self, unsigned oldKey,
                                             unsigned newKey);
    static void* NFS_THISCALL RepointSecondaryKey(void* self, unsigned oldKey,
                                                 unsigned newKey);
    static void NFS_THISCALL ResolveTextures(void* self);
    static void NFS_THISCALL ResolveSecondary(void* self);
    static unsigned char NFS_THISCALL TexturesLoaded(void* self, void* owner);
    static unsigned char NFS_THISCALL TexturesUnloaded(void* self, void* owner);
};

}  // namespace nfs::file
