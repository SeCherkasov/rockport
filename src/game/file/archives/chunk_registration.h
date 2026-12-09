#pragma once

#include "core/original.h"
#include "game/file/archives/key_presence_table.h"

namespace nfs::render {
struct RenderResource;
template<class Resource> struct RenderResourceList;
}  // namespace nfs::render

namespace nfs::file {

struct StreamPackHeaderTables;

// Borrowed tables and records stay in the loaded archive image. These owners
// publish/unpublish references; they never free the archive storage.
class StreamChunkRegistration final {
public:
    static void* Decode(void* block);
    static void* AdoptRead(StreamPackHeaderTables* request);
    static unsigned VisitLoaded();
    static void* FindHeldValue(void* owner, void* value);
    static void* FindHeldRecord(void* owner, void* value);
};

class StreamingRequestRing final {
public:
    static int Enlist(void* node);
    static int Delist(void* node);

    static render::RenderResourceList<render::RenderResource>& Resources() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return resources_;
#else
        return *reinterpret_cast<render::RenderResourceList<render::RenderResource>*>(
            0x0091c0ecu);
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    // The render lifecycle clears and destroys the resources in this ring.
    static render::RenderResourceList<render::RenderResource> resources_;
#endif
};

class VramChunkRegistry final {
public:
    static void* Load(void* block);
};

// Names are six raw words. Hashing remains the native string operation;
// no terminator or bounded string policy is added here.
struct __attribute__((may_alias)) TextureRecordName {
    unsigned volatile words[6];
};
static_assert(sizeof(TextureRecordName) == 0x18);
struct TextureRecordSetNameArguments;
struct TextureRecordSwapNameArguments;
struct TextureRecordRegistryEntries;

class TextureRecordRegistry final {
public:
    static void* AtIndex(int index);
    static int SetName(unsigned key, const TextureRecordName* source);
    static int SwapNames(unsigned firstKey, unsigned secondKey);
    static void* FindByHolder(void* value);
    static void* NFS_THISCALL Initialize(void* self, void* owner, void* tag,
                                        const char* name, const char* extra);
    // Native Bind replies with the word stored in entry; Unbind replies with
    // the decremented presence bucket, or null if no binding was found.
    static unsigned NFS_THISCALL Bind(void* self, void* entry, unsigned first,
                                      void* found);
    static unsigned char* NFS_THISCALL Unbind(void* self, void* entry, unsigned first,
                                              void* found);
    // The caller already sampled key presence when unloaded records are allowed.
    static void* FindInPack(void* pack, unsigned key);
    static void* NFS_THISCALL FindReady(void* self, unsigned key);

private:
    friend struct TextureRecordRegistryEntries;
    // Legacy fronts borrow their actual argument cells: source and secondKey
    // are read after acquisition, at the same stage as native.
    static int SetNameBorrowed(TextureRecordSetNameArguments& arguments);
    static int SwapNamesBorrowed(TextureRecordSwapNameArguments& arguments);
};

class ChunkModelReference final {
public:
    static void NFS_THISCALL Forward(void* self, unsigned value);
    static int NFS_THISCALL SplitBounds(void* self, void* first, void* second);
    static void* NFS_THISCALL NextRecord(void* self, void* probe);
    static void* NFS_THISCALL FindRecord(void* self, unsigned key);
    static void* NFS_THISCALL QueryBounds(void* self, void* owner, unsigned mode);
    static int NFS_THISCALL HasBounds(void* self, void* owner, unsigned mode);
};

}  // namespace nfs::file
